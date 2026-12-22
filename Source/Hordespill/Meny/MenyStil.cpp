#include "MenyStil.h"

#include "Fonts/CompositeFont.h"
#include "../HordespillTypes.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"

namespace
{
	/** Skriften leses rett fra ttf-filen, saa den trenger ingen asset. */
	TSharedPtr<const FCompositeFont> LoadFont(const TCHAR* File)
	{
		const FString Path = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Meny/Font") / File);
		if (!FPaths::FileExists(Path)) { return nullptr; }
		return MakeShared<FStandaloneCompositeFont>(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	}

	FSlateFontInfo MakeFont(const TSharedPtr<const FCompositeFont>& Font, float Size, int32 Spacing)
	{
		FSlateFontInfo Info = Font ? FSlateFontInfo(Font, Size) : FCoreStyle::GetDefaultFontStyle("Regular", Size);
		Info.LetterSpacing = Spacing;
		return Info;
	}

	void Lines(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const TArray<FVector2f>& Points, const FLinearColor& Tint, float Thickness)
	{
		FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Tint, true, Thickness);
	}
}

FLinearColor MenyStil::Ink(float Alpha) { return FLinearColor(FColor(0x15, 0x17, 0x2B)).CopyWithNewOpacity(Alpha); }
FLinearColor MenyStil::Cream(float Alpha) { return FLinearColor(Hordespill::Cream).CopyWithNewOpacity(Alpha); }
FLinearColor MenyStil::Gold(float Alpha) { return FLinearColor(FColor(0xF2, 0xD0, 0x8A)).CopyWithNewOpacity(Alpha); }

FSlateFontInfo MenyStil::Heading(float Size, int32 Spacing)
{
	static const TSharedPtr<const FCompositeFont> Font = LoadFont(TEXT("Marcellus-Regular.ttf"));
	return MakeFont(Font, Size, Spacing);
}

FSlateFontInfo MenyStil::Body(float Size, EWeight Weight, int32 Spacing)
{
	static const TSharedPtr<const FCompositeFont> Fonts[] = { LoadFont(TEXT("Outfit-Regular.ttf")), LoadFont(TEXT("Outfit-Medium.ttf")), LoadFont(TEXT("Outfit-SemiBold.ttf")) };
	return MakeFont(Fonts[static_cast<int32>(Weight)], Size, Spacing);
}

void MenyStil::DrawGradient(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Offset, const FVector2f& Size, const FLinearColor& From, const FLinearColor& To, bool bAcross)
{
	TArray<FSlateGradientStop> Stops;
	// Myk start og slutt, ellers synes kanten der overgangen slutter.
	constexpr int32 Steps = 8;
	for (int32 Step = 0; Step <= Steps; ++Step)
	{
		const float Along = static_cast<float>(Step) / Steps;
		Stops.Add(FSlateGradientStop(Size * Along, FMath::Lerp(From, To, FMath::SmoothStep(0.f, 1.f, Along))));
	}
	// Slate kaller en overgang fra venstre til hoeyre for Orient_Vertical, etter retningen paa stripene.
	FSlateDrawElement::MakeGradient(Out, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Offset)), Stops, bAcross ? Orient_Vertical : Orient_Horizontal, ESlateDrawEffect::None);
}

void MenyStil::DrawBox(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Offset, const FVector2f& Size, const FLinearColor& Tint)
{
	FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Offset)), FCoreStyle::Get().GetBrush("GenericWhiteBox"), ESlateDrawEffect::None, Tint);
}

void MenyStil::DrawDiamond(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius, const FLinearColor& Tint)
{
	const FVector2f Side(Radius * UE_SQRT_2, Radius * UE_SQRT_2);
	const FPaintGeometry Place = Geometry.ToPaintGeometry(Side, FSlateLayoutTransform(Center - Side * 0.5f), FSlateRenderTransform(FQuat2D(UE_PI * 0.25f)), FVector2f(0.5f, 0.5f));
	FSlateDrawElement::MakeBox(Out, Layer, Place, FCoreStyle::Get().GetBrush("GenericWhiteBox"), ESlateDrawEffect::None, Tint);
}

void MenyStil::DrawDiamondLine(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness)
{
	const FVector2f Up(0.f, Radius), Right(Radius, 0.f);
	Lines(Out, Layer, Geometry, { Center - Up, Center + Right, Center + Up, Center - Right, Center - Up }, Tint, Thickness);
}

void MenyStil::DrawElement(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius, const FString& Element, const FLinearColor& Tint)
{
	DrawDiamond(Out, Layer, Geometry, Center, Radius, Ink(0.75f));
	DrawDiamondLine(Out, Layer + 1, Geometry, Center, Radius, Tint, 1.5f);
	const float R = Radius * 0.42f;
	const float Thick = FMath::Max(1.5f, Radius * 0.075f);
	auto At = [&](float X, float Y) { return Center + FVector2f(X, Y) * R; };
	if (Element == TEXT("Sound"))
	{
		const float Heights[] = { 0.35f, 0.8f, 1.05f, 0.6f, 0.3f };
		for (int32 Bar = 0; Bar < 5; ++Bar)
		{
			const float X = (Bar - 2) * 0.46f;
			Lines(Out, Layer + 1, Geometry, { At(X, -Heights[Bar]), At(X, Heights[Bar]) }, Tint, Thick);
		}
		return;
	}
	TArray<FVector2f> Points;
	if (Element == TEXT("Bloom"))
	{
		// Fem kronblader i ett strek.
		constexpr int32 Steps = 80;
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const float Angle = UE_TWO_PI * Step / Steps;
			const float Reach = 0.35f + 0.75f * FMath::Abs(FMath::Cos(Angle * 2.5f));
			Points.Add(At(FMath::Sin(Angle) * Reach, -FMath::Cos(Angle) * Reach));
		}
	}
	else
	{
		// Flamme: draape med en tunge inni.
		constexpr int32 Steps = 40;
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const float Angle = UE_TWO_PI * Step / Steps;
			const float Y = -FMath::Cos(Angle);
			const float Narrow = FMath::Pow((1.f + Y) * 0.5f, 0.8f);
			Points.Add(At(FMath::Sin(Angle) * Narrow * 1.05f + 0.18f * FMath::Sin((1.f - Y) * 2.2f), Y * 1.15f));
		}
		Lines(Out, Layer + 1, Geometry, { At(-0.3f, 0.75f), At(-0.12f, 0.2f), At(0.12f, -0.1f), At(0.32f, 0.4f), At(0.22f, 0.78f) }, Tint, Thick * 0.8f);
	}
	Lines(Out, Layer + 1, Geometry, Points, Tint, Thick);
}
