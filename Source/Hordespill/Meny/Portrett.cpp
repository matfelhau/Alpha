#include "Portrett.h"

#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/SlateBrush.h"

namespace
{
	/** Stort nok til 4K. Slate har ingen mindre utgaver aa velge mellom, saa store bilder ville flimret. */
	constexpr int32 Side = 320;

	TUniquePtr<FSlateBrush> Load(FName Figure)
	{
		static const bool bHidden = FParse::Param(FCommandLine::Get(), TEXT("HordeReserve"));
		const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Figur/Portrett") / Figure.ToString().ToLower() + TEXT(".png"));
		FImage Whole;
		if (bHidden || !FPaths::FileExists(File) || !FImageUtils::LoadImage(*File, Whole)) { return nullptr; }
		FImage Small;
		Whole.ResizeTo(Small, Side, Side, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
		UTexture2D* Texture = FImageUtils::CreateTexture2DFromImage(Small);
		if (!Texture) { return nullptr; }
		// Brukes av Slate, som ikke holder paa teksturen selv.
		Texture->AddToRoot();
		TUniquePtr<FSlateBrush> Brush = MakeUnique<FSlateBrush>();
		Brush->SetResourceObject(Texture);
		Brush->ImageSize = FVector2f(Side, Side);
		Brush->DrawAs = ESlateBrushDrawType::Image;
		return Brush;
	}

	/** Hvert bilde leses en gang. null for dem som mangler, saa disken ikke spoerres i hver rute. */
	const FSlateBrush* Find(FName Figure)
	{
		static TMap<FName, TUniquePtr<FSlateBrush>> Loaded;
		if (const TUniquePtr<FSlateBrush>* Known = Loaded.Find(Figure)) { return Known->Get(); }
		return Loaded.Add(Figure, Load(Figure)).Get();
	}
}

bool Portrett::Draw(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, FName Figure, const FVector2f& Center, float Radius, float Bright, float Fade)
{
	const FSlateBrush* Brush = Find(Figure);
	if (!Brush) { return false; }
	const FSlateResourceHandle Image = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Brush);
	if (!Image.IsValid()) { return false; }
	const uint8 Light = static_cast<uint8>(FMath::RoundToInt32(255.f * FMath::Clamp(Bright, 0.f, 1.f)));
	const FColor Tint(Light, Light, Light, static_cast<uint8>(FMath::RoundToInt32(255.f * FMath::Clamp(Fade, 0.f, 1.f))));
	const FSlateRenderTransform& Place = Geometry.GetAccumulatedRenderTransform();
	TArray<FSlateVertex> Corners;
	for (const FVector2f& Way : { FVector2f(0.f, -1.f), FVector2f(1.f, 0.f), FVector2f(0.f, 1.f), FVector2f(-1.f, 0.f) })
	{
		Corners.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Place, Center + Way * Radius, FVector2f(0.5f, 0.5f) + Way * 0.5f, Tint));
	}
	const TArray<SlateIndex> Triangles = { 0, 1, 2, 0, 2, 3 };
	FSlateDrawElement::MakeCustomVerts(Out, Layer, Image, Corners, Triangles, nullptr, 0, 0);
	return true;
}
