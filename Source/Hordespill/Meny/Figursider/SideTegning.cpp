#include "SideTegning.h"

#include "Brushes/SlateDynamicImageBrush.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "Layout/Clipping.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Textures/SlateShaderResource.h"

using namespace MenyStil;
using namespace RundeTegning;

namespace
{
	struct FCorner
	{
		FVector2f Place;
		/** Plassen i bildet, 0..1. */
		FVector2f Image;
	};

	/** Trekanter med et bilde paa, i vifte fra det foerste hjoernet. */
	void DrawFan(const FPen& Pen, const FSlateBrush& Picture, const TArray<FCorner>& Corners, const TArray<FLinearColor>& Tints)
	{
		const FSlateResourceHandle Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(Picture);
		const FSlateShaderResourceProxy* Proxy = Handle.GetResourceProxy();
		if (!Proxy) { return; }
		TArray<FSlateVertex> Vertices;
		TArray<SlateIndex> Triangles;
		for (int32 Index = 0; Index < Corners.Num(); ++Index)
		{
			// Smaa bilder deler tekstur med andre, og da er deres del et utsnitt av den.
			const FVector2f Image = Proxy->StartUV + Corners[Index].Image * Proxy->SizeUV;
			Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Pen.Geometry.GetAccumulatedRenderTransform(), Corners[Index].Place, Image, Tints[Index].ToFColor(false)));
			if (Index < 2) { continue; }
			Triangles.Add(0);
			Triangles.Add(static_cast<SlateIndex>(Index - 1));
			Triangles.Add(static_cast<SlateIndex>(Index));
		}
		FSlateDrawElement::MakeCustomVerts(Pen.Out, Pen.Layer, Handle, Vertices, Triangles, nullptr, 0, 0);
	}

	void DrawQuad(const FPen& Pen, const FSlateBrush& Picture, const FVector2f& Place, const FVector2f& Size, const FVector2f& From, const FVector2f& To, float Dim, float Alpha)
	{
		const FLinearColor Tint(Dim, Dim, Dim, Alpha * Pen.Fade);
		DrawFan(Pen, Picture, {
			{ Place, From },
			{ Place + FVector2f(Size.X, 0.f), FVector2f(To.X, From.Y) },
			{ Place + Size, To },
			{ Place + FVector2f(0.f, Size.Y), FVector2f(From.X, To.Y) } }, { Tint, Tint, Tint, Tint });
	}

	TArray<FString> Wrap(const FString& Text, const FSlateFontInfo& Font, float Width)
	{
		TArray<FString> Words;
		Text.ParseIntoArray(Words, TEXT(" "));
		TArray<FString> Lines;
		for (const FString& Word : Words)
		{
			const FString Longer = Lines.Num() > 0 ? Lines.Last() + TEXT(" ") + Word : Word;
			float Height = 0.f;
			if (Lines.Num() > 0 && Measure(Longer, Font, Height) <= Width) { Lines.Last() = Longer; }
			else { Lines.Add(Word); }
		}
		return Lines;
	}

	/** Bredden og hoeyden staar fast plassert i starten av en png-fil. */
	FVector2f ReadPngSize(const FString& Path)
	{
		uint8 Header[24] = {};
		const TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*Path));
		if (!Reader || Reader->TotalSize() < static_cast<int64>(sizeof(Header))) { return FVector2f(0.f, 0.f); }
		Reader->Serialize(Header, sizeof(Header));
		auto Read = [&Header](int32 At) { return static_cast<float>((Header[At] << 24) | (Header[At + 1] << 16) | (Header[At + 2] << 8) | Header[At + 3]); };
		return Header[1] == 'P' && Header[2] == 'N' && Header[3] == 'G' ? FVector2f(Read(16), Read(20)) : FVector2f(0.f, 0.f);
	}

	const FSlateBrush* FindPicture(const FString& Name)
	{
		static const bool bHidden = FParse::Param(FCommandLine::Get(), TEXT("HordeReserve"));
		if (bHidden) { return nullptr; }
		// Tomme svar huskes ogsaa, saa disken leses en gang per bilde.
		static TMap<FString, TSharedPtr<FSlateDynamicImageBrush>> Loaded;
		if (const TSharedPtr<FSlateDynamicImageBrush>* Known = Loaded.Find(Name)) { return Known->Get(); }
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Meny/Bilder") / Name + TEXT(".png"));
		TSharedPtr<FSlateDynamicImageBrush> Picture;
		if (FPaths::FileExists(Path))
		{
			const FVector2f Size = ReadPngSize(Path);
			if (Size.X > 0.f && Size.Y > 0.f) { Picture = MakeShared<FSlateDynamicImageBrush>(FName(*Path), Size); }
		}
		return Loaded.Add(Name, Picture).Get();
	}
}

// --- Deler ---

FPen SideTegning::Above(const FPen& Pen, int32 Layers)
{
	return FPen{ Pen.Out, Pen.Layer + Layers, Pen.Geometry, Pen.W, Pen.H, Pen.Fade };
}

void SideTegning::DrawTitle(const FPen& Pen, const FString& Title, const FLinearColor& Tint)
{
	Put(Pen, Title, Heading(51.f, 30), 98.f, 92.f, EAlign::Left, Cream());
	DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(107.f, 156.f), 7.f, Tint.CopyWithNewOpacity(Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(122.f, 155.f), FVector2f(820.f, 1.5f), Tint.CopyWithNewOpacity(0.9f * Pen.Fade), Tint.CopyWithNewOpacity(0.f), true);
}

void SideTegning::DrawFrame(const FPen& Pen, const FVector2f& Place, const FVector2f& Size, float Thickness, const FLinearColor& Tint)
{
	const FLinearColor Line = Tint.CopyWithNewOpacity(Tint.A * Pen.Fade);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place, FVector2f(Size.X, Thickness), Line);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place + FVector2f(0.f, Size.Y - Thickness), FVector2f(Size.X, Thickness), Line);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place + FVector2f(0.f, Thickness), FVector2f(Thickness, Size.Y - 2.f * Thickness), Line);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place + FVector2f(Size.X - Thickness, Thickness), FVector2f(Thickness, Size.Y - 2.f * Thickness), Line);
}

void SideTegning::DrawPanel(const FPen& Pen, const FVector2f& Place, const FVector2f& Size, float Glow, const FLinearColor& Tint)
{
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place, Size, Ink(0.88f * Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place, FVector2f(Size.X, Size.Y * 0.6f), Tint.CopyWithNewOpacity((0.07f + 0.17f * Glow) * Pen.Fade), Tint.CopyWithNewOpacity(0.f), false);
	DrawFrame(Above(Pen, 2), Place, Size, 1.5f + Glow, Tint.CopyWithNewOpacity(0.42f + 0.58f * Glow));
}

void SideTegning::DrawButton(const FPen& Pen, const FString& Label, const FVector2f& Place, const FVector2f& Size, float FontSize, bool bHot)
{
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place, Size, Ink(0.9f * Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, Place, Size, Gold((bHot ? 0.75f : 0.5f) * Pen.Fade), Gold((bHot ? 0.38f : 0.18f) * Pen.Fade), true);
	DrawFrame(Above(Pen, 2), Place, Size, 2.f, Gold());
	const float Middle = Place.Y + Size.Y * 0.5f;
	DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Place.X, Middle), 9.f, Gold(Pen.Fade));
	DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Place.X + Size.X, Middle), 9.f, Gold(Pen.Fade));
	Put(Pen, Label, Heading(FontSize, 60), Place.X + Size.X * 0.5f, Middle, EAlign::Center, Cream());
}

void SideTegning::DrawBar(const FPen& Pen, const FVector2f& Place, const FVector2f& Size, float Share, const FLinearColor& Tint)
{
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, Place, Size, Ink(0.85f * Pen.Fade));
	DrawFrame(Above(Pen, 1), Place, Size, 1.f, Gold(0.35f));
	const float Full = FMath::Clamp(Share, 0.f, 1.f);
	if (Full > 0.f) { DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Place, FVector2f(Size.X * Full, Size.Y), Tint.CopyWithNewOpacity(Pen.Fade)); }
}

int32 SideTegning::PutLines(const FPen& Pen, const FString& Text, const FSlateFontInfo& Font, float X, float Y, float Width, float Step, EAlign Align, const FLinearColor& Tint, bool bShadow)
{
	const TArray<FString> Lines = Wrap(Text, Font, Width);
	for (int32 Index = 0; Index < Lines.Num(); ++Index) { Put(Pen, Lines[Index], Font, X, Y + Step * Index, Align, Tint, bShadow); }
	return Lines.Num();
}

void SideTegning::DrawKeys(const FPen& Pen, const TArray<FString>& KeysAndMeanings)
{
	float X = 100.f;
	for (int32 Index = 0; Index + 1 < KeysAndMeanings.Num(); Index += 2)
	{
		X += Put(Pen, KeysAndMeanings[Index], Body(15.f, EWeight::SemiBold, 40), X, 1022.f, EAlign::Left, Gold()) + 9.f;
		X += Put(Pen, KeysAndMeanings[Index + 1], Body(15.f), X, 1022.f, EAlign::Left, Cream(0.85f)) + 34.f;
	}
}

// --- Tegn ---

void SideTegning::DrawMark(const FPen& Pen, FName Icon, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness)
{
	const FLinearColor Color = Tint.CopyWithNewOpacity(Tint.A * Pen.Fade);
	auto Path = [&](std::initializer_list<FVector2f> Points)
	{
		TArray<FVector2f> Placed;
		for (const FVector2f& Point : Points) { Placed.Add(Center + Point * Radius); }
		Stroke(Pen, Placed, Color, Thickness);
	};
	auto Arc = [&](const FVector2f& Middle, float Size, float From, float To)
	{
		TArray<FVector2f> Placed;
		for (int32 Step = 0; Step <= 24; ++Step)
		{
			const float Angle = UE_TWO_PI * FMath::Lerp(From, To, Step / 24.f);
			Placed.Add(Center + (Middle + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * Size) * Radius);
		}
		Stroke(Pen, Placed, Color, Thickness);
	};
	using P = FVector2f;
	if (Icon == TEXT("Lock"))
	{
		Path({ P(-0.75f, -0.1f), P(0.75f, -0.1f), P(0.75f, 0.95f), P(-0.75f, 0.95f), P(-0.75f, -0.1f) });
		Arc(P(0.f, -0.45f), 0.45f, -0.25f, 0.25f);
		for (const float X : { -0.45f, 0.45f }) { Path({ P(X, -0.45f), P(X, -0.1f) }); }
	}
	else if (Icon == TEXT("Heart") || Icon == TEXT("Vitality"))
	{
		TArray<FVector2f> Heart;
		for (int32 Step = 0; Step <= 48; ++Step)
		{
			const float Angle = UE_TWO_PI * Step / 48.f;
			const float Side = FMath::Sin(Angle);
			const float Y = (13.f * FMath::Cos(Angle) - 5.f * FMath::Cos(2.f * Angle) - 2.f * FMath::Cos(3.f * Angle) - FMath::Cos(4.f * Angle)) / 16.f;
			Heart.Add(Center + P(Side * Side * Side, -Y) * Radius);
		}
		Stroke(Pen, Heart, Color, Thickness);
	}
	else if (Icon == TEXT("Power"))
	{
		Path({ P(0.f, -1.1f), P(0.25f, -0.25f), P(1.1f, 0.f), P(0.25f, 0.25f), P(0.f, 1.1f), P(-0.25f, 0.25f), P(-1.1f, 0.f), P(-0.25f, -0.25f), P(0.f, -1.1f) });
	}
	else if (Icon == TEXT("None")) { Path({ P(-0.6f, 0.f), P(0.6f, 0.f) }); }
	else if (Icon == TEXT("Plus")) { Path({ P(-0.8f, 0.f), P(0.8f, 0.f) }); Path({ P(0.f, -0.8f), P(0.f, 0.8f) }); }
	else if (Icon == TEXT("Play")) { Path({ P(-0.6f, -0.95f), P(0.95f, 0.f), P(-0.6f, 0.95f), P(-0.6f, -0.95f) }); }
	else if (Icon == TEXT("Book"))
	{
		Path({ P(0.f, -0.55f), P(0.f, 0.9f) });
		for (const float Side : { -1.f, 1.f }) { Path({ P(0.f, -0.55f), P(0.5f * Side, -0.85f), P(1.1f * Side, -0.7f), P(1.1f * Side, 0.7f), P(0.5f * Side, 0.6f), P(0.f, 0.9f) }); }
	}
	else if (Icon == TEXT("Grid"))
	{
		for (const float X : { -0.85f, 0.15f })
		{
			for (const float Y : { -0.85f, 0.15f }) { Path({ P(X, Y), P(X + 0.7f, Y), P(X + 0.7f, Y + 0.7f), P(X, Y + 0.7f), P(X, Y) }); }
		}
	}
	else if (Icon == TEXT("Show"))
	{
		// En figur paa en scene: hodet, kroppen og gulvet.
		Arc(P(0.f, -0.62f), 0.34f, 0.f, 1.f);
		Path({ P(-0.62f, 0.7f), P(-0.4f, -0.05f), P(0.4f, -0.05f), P(0.62f, 0.7f) });
		Path({ P(-1.05f, 0.95f), P(1.05f, 0.95f) });
	}
	else if (Icon == TEXT("Previous")) { Path({ P(0.35f, -0.9f), P(-0.45f, 0.f), P(0.35f, 0.9f) }); }
	else if (Icon == TEXT("Next")) { Path({ P(-0.35f, -0.9f), P(0.45f, 0.f), P(-0.35f, 0.9f) }); }
	else if (Icon == TEXT("Turn"))
	{
		Arc(P(0.f, 0.f), 0.9f, 0.12f, 0.9f);
		Path({ P(-1.05f, -1.05f), P(-0.5f, -0.75f), P(-0.8f, -0.2f) });
	}
	else if (Icon == TEXT("Wheel"))
	{
		Arc(P(0.f, 0.f), 0.95f, 0.f, 1.f);
		for (int32 Spoke = 0; Spoke < 3; ++Spoke)
		{
			const float Angle = UE_TWO_PI * Spoke / 3.f;
			Path({ P(0.f, 0.f), P(FMath::Sin(Angle), -FMath::Cos(Angle)) * 0.95f });
		}
	}
	else if (Icon == TEXT("Arc"))
	{
		Arc(P(0.f, 0.85f), 1.3f, -0.16f, 0.16f);
		Arc(P(0.f, 1.05f), 1.05f, -0.14f, 0.14f);
	}
	else if (Icon == TEXT("Chord"))
	{
		for (const float Size : { 0.3f, 0.65f, 1.f }) { Arc(P(0.f, 0.f), Size, 0.f, 1.f); }
	}
	else { RundeTegning::DrawIcon(Pen, Icon, Center, Radius, Color, Thickness); }
}

FName SideTegning::GetAbilityIcon(FName Ability)
{
	if (Ability == TEXT("RadiantArc") || Ability == TEXT("Reap") || Ability == TEXT("FlareKick")) { return TEXT("Arc"); }
	if (Ability == TEXT("PetalRing")) { return TEXT("Rings"); }
	return Ability == TEXT("PowerChord") ? FName(TEXT("Chord")) : Ability;
}

void SideTegning::DrawSign(const FPen& Pen, FName Icon, const FVector2f& Center, float Radius, const FLinearColor& Tint, bool bFilled)
{
	DrawDiamond(Pen.Out, Pen.Layer, Pen.Geometry, Center, Radius, Ink(0.93f * Pen.Fade));
	if (bFilled) { DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Tint.CopyWithNewOpacity(0.26f * Tint.A * Pen.Fade)); }
	DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Tint.CopyWithNewOpacity(Tint.A * Pen.Fade), bFilled ? 2.4f : 1.5f);
	if (!Icon.IsNone()) { DrawMark(Pen, Icon, Center, Radius * 0.42f, Tint, FMath::Max(1.5f, Radius * 0.06f)); }
}

void SideTegning::DrawElementSign(const FPen& Pen, const FString& Element, const FVector2f& Center, float Radius, const FLinearColor& Tint, bool bFilled)
{
	const FLinearColor Color = Tint.CopyWithNewOpacity(Tint.A * Pen.Fade);
	if (Element.IsEmpty()) { DrawSign(Pen, TEXT("None"), Center, Radius, Gold(0.6f), false); return; }
	if (bFilled)
	{
		DrawDiamond(Pen.Out, Pen.Layer, Pen.Geometry, Center, Radius, Ink(0.93f * Pen.Fade));
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Tint.CopyWithNewOpacity(0.3f * Pen.Fade));
		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Color, FMath::Max(2.4f, Radius * 0.03f));
	}
	DrawElement(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Element, Color);
	// Fargen skal synes gjennom den moerke bunnen i tegnet.
	if (bFilled) { DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Tint.CopyWithNewOpacity(0.24f * Pen.Fade)); }
}

void SideTegning::DrawInside(const FPen& Pen, const FVector2f& Place, const FVector2f& Size, TFunctionRef<void()> Draw)
{
	Pen.Out.PushClip(FSlateClippingZone(Pen.Geometry.MakeChild(Size, FSlateLayoutTransform(Place))));
	Draw();
	Pen.Out.PopClip();
}

void SideTegning::DrawWedges(const FPen& Pen, const FVector2f& Center, float Reach, float Turn, const FLinearColor& Tint)
{
	constexpr int32 Count = 14;
	const FLinearColor Gone = Tint.CopyWithNewOpacity(0.f);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Start = Turn + UE_TWO_PI * Index / Count;
		const float End = Start + UE_TWO_PI * 0.36f / Count;
		DrawShape(Pen, { Center, Center + FVector2f(FMath::Sin(Start), -FMath::Cos(Start)) * Reach, Center + FVector2f(FMath::Sin(End), -FMath::Cos(End)) * Reach }, { Tint, Gone, Gone });
	}
}

void SideTegning::DrawGlow(const FPen& Pen, const FVector2f& Center, const FVector2f& Radius, const FLinearColor& Tint)
{
	// To vifter oppaa hverandre gir en mykere overgang enn en.
	for (const float Share : { 1.f, 0.6f })
	{
		constexpr int32 Steps = 32;
		TArray<FCorner> Corners = { { Center, FVector2f(0.5f, 0.5f) } };
		TArray<FLinearColor> Tints = { Tint.CopyWithNewOpacity(0.5f * Tint.A * Pen.Fade) };
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const float Angle = UE_TWO_PI * Step / Steps;
			Corners.Add({ Center + FVector2f(FMath::Sin(Angle) * Radius.X, -FMath::Cos(Angle) * Radius.Y) * Share, FVector2f(0.5f, 0.5f) });
			Tints.Add(Tint.CopyWithNewOpacity(0.f));
		}
		DrawFan(Pen, *FCoreStyle::Get().GetBrush("GenericWhiteBox"), Corners, Tints);
	}
}

void SideTegning::DrawShape(const FPen& Pen, const TArray<FVector2f>& Corners, const TArray<FLinearColor>& Tints)
{
	TArray<FCorner> Placed;
	TArray<FLinearColor> Faded;
	for (int32 Index = 0; Index < Corners.Num(); ++Index)
	{
		Placed.Add({ Corners[Index], FVector2f(0.5f, 0.5f) });
		Faded.Add(Tints[Index].CopyWithNewOpacity(Tints[Index].A * Pen.Fade));
	}
	DrawFan(Pen, *FCoreStyle::Get().GetBrush("GenericWhiteBox"), Placed, Faded);
}

void SideTegning::DrawEllipse(const FPen& Pen, const FVector2f& Center, const FVector2f& Radius, const FLinearColor& Tint, float Thickness)
{
	constexpr int32 Steps = 72;
	TArray<FVector2f> Points;
	for (int32 Step = 0; Step <= Steps; ++Step)
	{
		const float Angle = UE_TWO_PI * Step / Steps;
		Points.Add(Center + FVector2f(FMath::Sin(Angle) * Radius.X, -FMath::Cos(Angle) * Radius.Y));
	}
	Stroke(Pen, Points, Tint.CopyWithNewOpacity(Tint.A * Pen.Fade), Thickness);
}

// --- Bilder ---

void SideTegning::DrawPicture(const FPen& Pen, const FSlateBrush& Picture, const FVector2f& Place, const FVector2f& Size, const FVector2f& Focus, float Dim, float Alpha)
{
	const FVector2f Whole(Picture.ImageSize.X, Picture.ImageSize.Y);
	const float Scale = FMath::Max(Size.X / Whole.X, Size.Y / Whole.Y);
	const FVector2f Share(Size.X / (Whole.X * Scale), Size.Y / (Whole.Y * Scale));
	const FVector2f From(FMath::Clamp(Focus.X - Share.X * 0.5f, 0.f, 1.f - Share.X), FMath::Clamp(Focus.Y - Share.Y * 0.5f, 0.f, 1.f - Share.Y));
	DrawQuad(Pen, Picture, Place, Size, From, From + Share, Dim, Alpha);
}

void SideTegning::DrawWhole(const FPen& Pen, const FSlateBrush& Picture, const FVector2f& Center, const FVector2f& Most, float Dim, float Alpha)
{
	const FVector2f Whole(Picture.ImageSize.X, Picture.ImageSize.Y);
	const FVector2f Size = Whole * FMath::Min(Most.X / Whole.X, Most.Y / Whole.Y);
	DrawQuad(Pen, Picture, Center - Size * 0.5f, Size, FVector2f(0.f, 0.f), FVector2f(1.f, 1.f), Dim, Alpha);
}

void SideTegning::DrawSlice(const FPen& Pen, const FSlateBrush* Picture, const FVector2f& Place, const FVector2f& Size, const TArray<FVector2f>& Corners, const TArray<FLinearColor>& Tints)
{
	TArray<FCorner> Placed;
	TArray<FLinearColor> Faded;
	for (int32 Index = 0; Index < Corners.Num(); ++Index)
	{
		const FVector2f Image = Picture ? (Corners[Index] - Place) / Size : FVector2f(0.5f, 0.5f);
		Placed.Add({ Corners[Index], FVector2f(FMath::Clamp(Image.X, 0.f, 1.f), FMath::Clamp(Image.Y, 0.f, 1.f)) });
		Faded.Add(Tints[Index].CopyWithNewOpacity(Tints[Index].A * Pen.Fade));
	}
	DrawFan(Pen, Picture ? *Picture : *FCoreStyle::Get().GetBrush("GenericWhiteBox"), Placed, Faded);
}

void SideTegning::DrawPlaced(const FPen& Pen, const FSlateBrush& Picture, const TArray<FVector2f>& Corners)
{
	const FLinearColor Tint = FLinearColor::White.CopyWithNewOpacity(Pen.Fade);
	DrawFan(Pen, Picture, { { Corners[0], FVector2f(0.f, 0.f) }, { Corners[1], FVector2f(1.f, 0.f) }, { Corners[2], FVector2f(1.f, 1.f) }, { Corners[3], FVector2f(0.f, 1.f) } }, { Tint, Tint, Tint, Tint });
}

void SideTegning::DrawPictureDiamond(const FPen& Pen, const FSlateBrush& Picture, const FVector2f& Center, float Radius, const FVector2f& Focus, float Zoom)
{
	const FVector2f Whole(Picture.ImageSize.X, Picture.ImageSize.Y);
	// Halve ruteren i bildet. Zoom 1 fyller den korteste siden.
	const float Reach = 0.5f * FMath::Min(Whole.X, Whole.Y) / FMath::Max(Zoom, 1.f);
	const FVector2f Half(Reach / Whole.X, Reach / Whole.Y);
	const FVector2f Middle(FMath::Clamp(Focus.X, Half.X, 1.f - Half.X), FMath::Clamp(Focus.Y, Half.Y, 1.f - Half.Y));
	const FLinearColor Tint = FLinearColor::White.CopyWithNewOpacity(Pen.Fade);
	TArray<FCorner> Corners;
	for (const FVector2f& Way : { FVector2f(0.f, -1.f), FVector2f(1.f, 0.f), FVector2f(0.f, 1.f), FVector2f(-1.f, 0.f) })
	{
		Corners.Add({ Center + Way * Radius, FVector2f(Middle.X + Way.X * Half.X, Middle.Y + Way.Y * Half.Y) });
	}
	DrawFan(Pen, Picture, Corners, { Tint, Tint, Tint, Tint });
}

void SideTegning::DrawCell(const FPen& Pen, const FSlateBrush& Sheet, int32 Cell, int32 Columns, int32 Rows, const FVector2f& Place, const FVector2f& Size)
{
	const FVector2f Share(1.f / Columns, 1.f / Rows);
	const FVector2f From((Cell % Columns) * Share.X, (Cell / Columns) * Share.Y);
	DrawQuad(Pen, Sheet, Place, Size, From, From + Share, 1.f, 1.f);
}

const FSlateBrush* SideBilder::FindPortrait(FName Figure, bool bLarge)
{
	const FSlateBrush* Large = bLarge ? FindPicture(FString(TEXT("Figur/")) + Figure.ToString() + TEXT("_large")) : nullptr;
	return Large ? Large : FindPicture(FString(TEXT("Figur/")) + Figure.ToString());
}

const FSlateBrush* SideBilder::FindChest() { return FindPicture(TEXT("Kiste/Kiste")); }
const FSlateBrush* SideBilder::FindChestGems(int32 Stars) { return FindPicture(FString::Printf(TEXT("Kiste/Steiner_%d"), FMath::Clamp(Stars, 3, 5))); }
const FSlateBrush* SideBilder::FindCutout(FName Figure) { return FindPicture(FString(TEXT("Forside/")) + Figure.ToString()); }
const FSlateBrush* SideBilder::FindPlay(FName Ability, const FString& Element) { return FindPicture(FString::Printf(TEXT("Spillestil/%s_%s"), *Ability.ToString(), *Element)); }
const FSlateBrush* SideBilder::FindWeapon(FName Weapon) { return FindPicture(FString(TEXT("Vaapen/")) + Weapon.ToString()); }
const FSlateBrush* SideBilder::FindEnemy(FName Enemy) { return FindPicture(FString(TEXT("Fiende/")) + Enemy.ToString()); }
const FSlateBrush* SideBilder::FindPose(FName Figure, int32 Pose) { return FindPicture(FString::Printf(TEXT("Positur/%s_%d"), *Figure.ToString(), Pose)); }
const FSlateBrush* SideBilder::FindTrophy(FName Boss) { return FindPicture(FString(TEXT("Trofe/")) + Boss.ToString()); }
const FSlateBrush* SideBilder::FindBackdrop(FName Name) { return Name.IsNone() ? nullptr : FindPicture(FString(TEXT("Bakgrunn/")) + Name.ToString()); }
const FSlateBrush* SideBilder::FindFilm(FName Ability, const FString& Element) { return FindPicture(FString::Printf(TEXT("Film/%s_%s"), *Ability.ToString(), *Element)); }
