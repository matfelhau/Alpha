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

namespace
{
	float TextScale = 1.f;
	constexpr float LargeText = 30.f;
}

void MenyStil::SetTextScale(float Scale) { TextScale = Scale; }

TAttribute<FSlateFontInfo> MenyStil::Scaled(const FSlateFontInfo& Font)
{
	if (Font.Size >= LargeText) { return Font; }
	return TAttribute<FSlateFontInfo>::CreateLambda([Font]
	{
		FSlateFontInfo Now = Font;
		Now.Size *= TextScale;
		return Now;
	});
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

void MenyStil::DrawCard(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Size, float Glow, float Fade, bool bDiamonds)
{
	DrawBox(Out, Layer, Geometry, FVector2f::ZeroVector, Size, Ink(0.86f * Fade));
	DrawGradient(Out, Layer + 1, Geometry, FVector2f::ZeroVector, FVector2f(Size.X, Size.Y * 0.6f), Gold((0.08f + 0.2f * Glow) * Fade), Gold(0.f), false);
	const FLinearColor Line = Gold((0.4f + 0.6f * Glow) * Fade);
	const float Thick = 1.5f + Glow;
	DrawBox(Out, Layer + 2, Geometry, FVector2f::ZeroVector, FVector2f(Size.X, Thick), Line);
	DrawBox(Out, Layer + 2, Geometry, FVector2f(0.f, Size.Y - Thick), FVector2f(Size.X, Thick), Line);
	DrawBox(Out, Layer + 2, Geometry, FVector2f::ZeroVector, FVector2f(Thick, Size.Y), Line);
	DrawBox(Out, Layer + 2, Geometry, FVector2f(Size.X - Thick, 0.f), FVector2f(Thick, Size.Y), Line);
	if (!bDiamonds) { return; }
	DrawDiamond(Out, Layer + 3, Geometry, FVector2f(Size.X * 0.5f, 0.f), 6.f + 3.f * Glow, Gold(Fade));
	DrawDiamond(Out, Layer + 3, Geometry, FVector2f(Size.X * 0.5f, Size.Y), 6.f + 3.f * Glow, Gold(Fade));
}

void MenyStil::DrawArrow(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Start, float Length, const FLinearColor& Tint)
{
	const FVector2f End = Start + FVector2f(Length, 0.f);
	Lines(Out, Layer, Geometry, { Start, End }, Tint, 2.f);
	Lines(Out, Layer, Geometry, { End - FVector2f(12.f, 10.f), End, End - FVector2f(12.f, -10.f) }, Tint, 2.f);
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
	else if (Element == TEXT("Time"))
	{
		// Urskive med to visere.
		constexpr int32 Steps = 40;
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const float Angle = UE_TWO_PI * Step / Steps;
			Points.Add(At(FMath::Sin(Angle) * 1.05f, -FMath::Cos(Angle) * 1.05f));
		}
		Lines(Out, Layer + 1, Geometry, { At(0.f, -0.72f), At(0.f, 0.f), At(0.45f, 0.3f) }, Tint, Thick);
	}
	else if (Element == TEXT("Gravity"))
	{
		// Kule med en skraa bane rundt.
		constexpr int32 Steps = 40;
		TArray<FVector2f> Ball;
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const float Angle = UE_TWO_PI * Step / Steps;
			const float X = FMath::Cos(Angle) * 1.2f;
			const float Y = FMath::Sin(Angle) * 0.4f;
			Points.Add(At(X * 0.9f + Y * 0.44f, Y * 0.9f - X * 0.44f));
			Ball.Add(At(FMath::Cos(Angle) * 0.5f, FMath::Sin(Angle) * 0.5f));
		}
		Lines(Out, Layer + 1, Geometry, Ball, Tint, Thick * 1.4f);
	}
	else if (Element == TEXT("Magnetism"))
	{
		// Hesteskomagnet med aapningen opp, og en strek som skiller polene.
		constexpr int32 Steps = 20;
		Points.Add(At(-0.85f, -1.05f));
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const float Angle = UE_PI * Step / Steps;
			Points.Add(At(-FMath::Cos(Angle) * 0.85f, 0.15f + FMath::Sin(Angle) * 0.85f));
		}
		Points.Add(At(0.85f, -1.05f));
		Points.Add(At(0.35f, -1.05f));
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const float Angle = UE_PI * Step / Steps;
			Points.Add(At(FMath::Cos(Angle) * 0.35f, 0.15f + FMath::Sin(Angle) * 0.35f));
		}
		Points.Add(At(-0.35f, -1.05f));
		Points.Add(At(-0.85f, -1.05f));
		Lines(Out, Layer + 1, Geometry, { At(-0.85f, -0.6f), At(-0.35f, -0.6f) }, Tint, Thick);
		Lines(Out, Layer + 1, Geometry, { At(0.35f, -0.6f), At(0.85f, -0.6f) }, Tint, Thick);
	}
	else if (Element == TEXT("Ink"))
	{
		// Fjaerpenn paa skraa, med splitt i spissen og en strek under.
		Points = { At(-0.55f, 0.75f), At(-0.5f, 0.1f), At(0.05f, -0.6f), At(0.95f, -1.1f), At(0.7f, -0.2f), At(0.1f, 0.45f), At(-0.55f, 0.75f) };
		Lines(Out, Layer + 1, Geometry, { At(-0.55f, 0.75f), At(0.35f, -0.4f) }, Tint, Thick * 0.8f);
		Lines(Out, Layer + 1, Geometry, { At(-0.8f, 1.1f), At(-0.1f, 0.98f), At(0.8f, 1.08f) }, Tint, Thick);
	}
	else if (Element == TEXT("Water"))
	{
		// Draape med spiss topp, og et gjenskinn i siden.
		constexpr int32 Steps = 40;
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const float Angle = UE_TWO_PI * Step / Steps;
			const float Y = -FMath::Cos(Angle);
			Points.Add(At(FMath::Sin(Angle) * (1.f + Y) * 0.6f, Y * 1.1f));
		}
		Lines(Out, Layer + 1, Geometry, { At(-0.42f, 0.4f), At(-0.32f, 0.68f), At(-0.06f, 0.82f) }, Tint, Thick * 0.8f);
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

FLinearColor MenyStil::Rarity(int32 Stars, float Alpha)
{
	if (Stars == 3) { return FLinearColor(FColor(0x7C, 0xC4, 0xFF)).CopyWithNewOpacity(Alpha); }
	if (Stars == 4) { return FLinearColor(FColor(0xB4, 0x8C, 0xFF)).CopyWithNewOpacity(Alpha); }
	return Gold(Alpha);
}

void MenyStil::DrawStar(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius, const FLinearColor& Tint)
{
	// Streker utenfra og inn fyller hele stjernen.
	constexpr float Thickness = 2.f;
	for (float Size = Radius; Size > 0.5f; Size -= Thickness)
	{
		TArray<FVector2f> Points;
		for (int32 Corner = 0; Corner <= 10; ++Corner)
		{
			const float Angle = UE_PI * Corner / 5.f;
			Points.Add(Center + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * (Corner % 2 == 0 ? Size : Size * 0.45f));
		}
		Lines(Out, Layer, Geometry, Points, Tint, Thickness);
	}
}

void MenyStil::DrawUpgrade(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius, FName Icon, const FLinearColor& Tint, float Full)
{
	// Element nummer to har samme tegn som paa Characters.
	static const FName Elements[] = { TEXT("Fire"), TEXT("Sound"), TEXT("Bloom"), TEXT("Water"), TEXT("Time"), TEXT("Gravity"), TEXT("Magnetism"), TEXT("Ink") };
	for (const FName Element : Elements)
	{
		if (Icon != Element) { continue; }
		DrawElement(Out, Layer, Geometry, Center, Radius, Icon.ToString(), Tint);
		return;
	}
	const FLinearColor Bronze = FLinearColor(FColor(0x6B, 0x52, 0x2A)).CopyWithNewOpacity(Tint.A);
	DrawDiamond(Out, Layer, Geometry, Center, Radius, FMath::Lerp(Ink(0.75f * Tint.A), Bronze, Full));
	DrawDiamondLine(Out, Layer + 1, Geometry, Center, Radius, Tint, 1.5f + 1.5f * Full);
	const float R = Radius * 0.42f;
	const float Thick = FMath::Max(1.5f, Radius * 0.06f);
	auto Stroke = [&](const TArray<FVector2f>& Points)
	{
		TArray<FVector2f> Placed;
		for (const FVector2f& Point : Points) { Placed.Add(Center + Point * R); }
		Lines(Out, Layer + 1, Geometry, Placed, Tint, Thick);
	};
	auto Arc = [&](const FVector2f& Middle, float Size, float From, float To)
	{
		TArray<FVector2f> Points;
		for (int32 Step = 0; Step <= 32; ++Step)
		{
			const float Angle = UE_TWO_PI * FMath::Lerp(From, To, Step / 32.f);
			Points.Add(Middle + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * Size);
		}
		Stroke(Points);
	};
	using P = FVector2f;
	if (Icon == TEXT("Reach"))
	{
		Stroke({ P(-1.f, 0.f), P(1.f, 0.f) });
		Stroke({ P(-0.6f, -0.4f), P(-1.f, 0.f), P(-0.6f, 0.4f) });
		Stroke({ P(0.6f, -0.4f), P(1.f, 0.f), P(0.6f, 0.4f) });
	}
	else if (Icon == TEXT("Tempo"))
	{
		Arc(P(0.f, 0.f), 0.95f, 0.f, 1.f);
		Stroke({ P(0.f, -0.6f), P(0.f, 0.f), P(0.42f, 0.25f) });
	}
	else if (Icon == TEXT("Power"))
	{
		Stroke({ P(0.f, -1.1f), P(0.25f, -0.25f), P(1.1f, 0.f), P(0.25f, 0.25f), P(0.f, 1.1f), P(-0.25f, 0.25f), P(-1.1f, 0.f), P(-0.25f, -0.25f), P(0.f, -1.1f) });
	}
	else if (Icon == TEXT("Swift"))
	{
		for (const float X : { -0.75f, -0.1f, 0.55f }) { Stroke({ P(X - 0.2f, -0.7f), P(X + 0.4f, 0.f), P(X - 0.2f, 0.7f) }); }
	}
	else if (Icon == TEXT("Magnet"))
	{
		Arc(P(0.f, 0.1f), 0.8f, 0.25f, 0.75f);
		for (const float X : { -0.8f, 0.8f })
		{
			Stroke({ P(X, 0.1f), P(X, -0.9f) });
			Stroke({ P(X - 0.22f, -0.5f), P(X + 0.22f, -0.5f) });
		}
	}
	else if (Icon == TEXT("Vitality"))
	{
		TArray<FVector2f> Heart;
		for (int32 Step = 0; Step <= 48; ++Step)
		{
			const float Angle = UE_TWO_PI * Step / 48.f;
			const float X = FMath::Pow(FMath::Sin(Angle), 3.f);
			const float Y = (13.f * FMath::Cos(Angle) - 5.f * FMath::Cos(2.f * Angle) - 2.f * FMath::Cos(3.f * Angle) - FMath::Cos(4.f * Angle)) / 16.f;
			Heart.Add(P(X, -Y));
		}
		Stroke(Heart);
	}
	else if (Icon == TEXT("Mend"))
	{
		// Kors i omriss.
		Stroke({ P(-0.35f, -1.f), P(0.35f, -1.f), P(0.35f, -0.35f), P(1.f, -0.35f), P(1.f, 0.35f), P(0.35f, 0.35f), P(0.35f, 1.f), P(-0.35f, 1.f), P(-0.35f, 0.35f), P(-1.f, 0.35f), P(-1.f, -0.35f), P(-0.35f, -0.35f), P(-0.35f, -1.f) });
	}
	else if (Icon == TEXT("Fusion"))
	{
		// To ringer som gaar inn i hverandre.
		Arc(P(-0.4f, 0.f), 0.7f, 0.f, 1.f);
		Arc(P(0.4f, 0.f), 0.7f, 0.f, 1.f);
	}
	else if (Icon == TEXT("CritChance"))
	{
		// Sikte.
		Arc(P(0.f, 0.f), 0.7f, 0.f, 1.f);
		for (const P& Side : { P(0.f, -1.f), P(1.f, 0.f), P(0.f, 1.f), P(-1.f, 0.f) }) { Stroke({ Side * 0.35f, Side * 1.1f }); }
	}
	else if (Icon == TEXT("CritDamage"))
	{
		// Pil ut av et brudd.
		Stroke({ P(-0.9f, 0.9f), P(0.85f, -0.85f) });
		Stroke({ P(0.15f, -0.9f), P(0.9f, -0.9f), P(0.9f, -0.15f) });
		Stroke({ P(-0.9f, -0.5f), P(-0.3f, -0.5f) });
		Stroke({ P(0.3f, 0.6f), P(0.9f, 0.6f) });
	}
	else if (Icon == TEXT("Potency"))
	{
		// Draape med et pluss i.
		Stroke({ P(-0.62f, 0.05f), P(0.f, -1.1f), P(0.62f, 0.05f) });
		Arc(P(0.f, 0.35f), 0.69f, 0.18f, 0.82f);
		Stroke({ P(-0.28f, 0.35f), P(0.28f, 0.35f) });
		Stroke({ P(0.f, 0.07f), P(0.f, 0.63f) });
	}
	else
	{
		DrawDiamond(Out, Layer + 1, Geometry, Center, R * 0.6f, Tint);
	}
}

void MenyStil::DrawRays(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Length, float Turn, const FLinearColor& Tint)
{
	constexpr int32 NumRays = 14;
	for (int32 Ray = 0; Ray < NumRays; ++Ray)
	{
		const float Angle = Turn + UE_TWO_PI * static_cast<float>(Ray) / NumRays;
		const float Reach = Length * (Ray % 2 == 0 ? 1.f : 0.72f);
		const FVector2f Way(FMath::Cos(Angle), FMath::Sin(Angle));
		// Flere tynnere streker oppaa hverandre gir en myk kant.
		for (const float Width : { 64.f, 40.f, 18.f })
		{
			const TArray<FVector2f> Points = { Center, Center + Way * (Reach * 0.5f), Center + Way * Reach };
			const TArray<FLinearColor> Colors = { Tint, Tint.CopyWithNewOpacity(Tint.A * 0.55f), Tint.CopyWithNewOpacity(0.f) };
			FSlateDrawElement::MakeLines(Out, Layer, Geometry.ToPaintGeometry(), Points, Colors, ESlateDrawEffect::None, FLinearColor::White, true, Width);
		}
	}
}
