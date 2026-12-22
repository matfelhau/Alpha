#include "RundeTegning.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "MenyStil.h"
#include "Rendering/SlateRenderer.h"

using namespace MenyStil;

float RundeTegning::Measure(const FString& Line, const FSlateFontInfo& Font, float& OutHeight)
{
	const FVector2f Size = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Line, Font);
	OutHeight = Size.Y;
	return Size.X;
}

float RundeTegning::Put(const FPen& Pen, const FString& Line, const FSlateFontInfo& Font, float X, float Y, EAlign Align, const FLinearColor& Tint, bool bShadow)
{
	float Height = 0.f;
	const float Width = Measure(Line, Font, Height);
	const float Left = Align == EAlign::Left ? X : Align == EAlign::Right ? X - Width : X - Width * 0.5f;
	const FVector2f Size(Width, Height);
	const FVector2f Place(Left, Y - Height * 0.5f);
	if (bShadow) { FSlateDrawElement::MakeText(Pen.Out, Pen.Layer + 3, Pen.Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Place + FVector2f(0.f, 1.5f))), Line, Font, ESlateDrawEffect::None, Ink(0.6f * Tint.A * Pen.Fade)); }
	FSlateDrawElement::MakeText(Pen.Out, Pen.Layer + 4, Pen.Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Place)), Line, Font, ESlateDrawEffect::None, Tint.CopyWithNewOpacity(Tint.A * Pen.Fade));
	return Width;
}

void RundeTegning::Stroke(const FPen& Pen, const TArray<FVector2f>& Points, const FLinearColor& Tint, float Thickness)
{
	FSlateDrawElement::MakeLines(Pen.Out, Pen.Layer + 2, Pen.Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Tint, true, Thickness);
}

void RundeTegning::DrawKey(const FPen& Pen, const FString& Key, const FVector2f& Center)
{
	const FSlateFontInfo Font = Body(13.f, EWeight::SemiBold);
	float Ignored = 0.f;
	const FVector2f Size(FMath::Max(30.f, Measure(Key, Font, Ignored) + 16.f), 26.f);
	DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center - Size * 0.5f, Size, Gold(0.75f * Pen.Fade));
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center - Size * 0.5f + FVector2f(1.5f, 1.5f), Size - FVector2f(3.f, 3.f), Ink(Pen.Fade));
	Put(Pen, Key, Font, Center.X, Center.Y, EAlign::Center, Gold());
}

void RundeTegning::DrawIcon(const FPen& Pen, FName Icon, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness)
{
	auto Path = [&](std::initializer_list<FVector2f> Points)
	{
		TArray<FVector2f> Placed;
		for (const FVector2f& Point : Points) { Placed.Add(Center + Point * Radius); }
		Stroke(Pen, Placed, Tint, Thickness);
	};
	auto Arc = [&](const FVector2f& Middle, float Size, float From, float To)
	{
		TArray<FVector2f> Placed;
		for (int32 Step = 0; Step <= 24; ++Step)
		{
			const float Angle = UE_TWO_PI * FMath::Lerp(From, To, Step / 24.f);
			Placed.Add(Center + (Middle + FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle)) * Size) * Radius);
		}
		Stroke(Pen, Placed, Tint, Thickness);
	};
	using P = FVector2f;
	if (Icon == TEXT("Trail"))
	{
		Path({ P(-1.f, 0.7f), P(-0.5f, 0.2f), P(0.f, 0.5f), P(0.5f, -0.1f), P(1.f, -0.6f) });
		Path({ P(-0.6f, 0.95f), P(0.f, 0.95f) });
		Path({ P(0.3f, 0.55f), P(0.8f, 0.2f) });
	}
	else if (Icon == TEXT("Burst"))
	{
		Arc(P(0.f, 0.f), 0.35f, 0.f, 1.f);
		for (int32 Ray = 0; Ray < 8; ++Ray)
		{
			const float Angle = Ray * UE_PI * 0.25f;
			const P Out(FMath::Sin(Angle), FMath::Cos(Angle));
			Path({ Out * 0.6f, Out * 1.1f });
		}
	}
	else if (Icon == TEXT("Reroll"))
	{
		// To piler i ring.
		Arc(P(0.f, 0.f), 0.85f, 0.05f, 0.42f);
		Arc(P(0.f, 0.f), 0.85f, 0.55f, 0.92f);
		Path({ P(0.05f, 0.5f), P(0.41f, 0.74f), P(0.62f, 1.1f) });
		Path({ P(-0.05f, -0.5f), P(-0.41f, -0.74f), P(-0.62f, -1.1f) });
	}
	else if (Icon == TEXT("Banish"))
	{
		Path({ P(0.f, -1.1f), P(1.1f, 0.f), P(0.f, 1.1f), P(-1.1f, 0.f), P(0.f, -1.1f) });
		Path({ P(-0.3f, -0.3f), P(0.3f, 0.3f) });
		Path({ P(0.3f, -0.3f), P(-0.3f, 0.3f) });
	}
	else if (Icon == TEXT("Hold"))
	{
		Path({ P(-0.6f, -1.f), P(0.6f, -1.f), P(0.6f, 1.f), P(0.f, 0.45f), P(-0.6f, 1.f), P(-0.6f, -1.f) });
	}
	else if (Icon == TEXT("Drop"))
	{
		// En fot som treffer bakken, og ringen den gir.
		Path({ P(0.f, -1.f), P(0.f, 0.25f) });
		Path({ P(-0.42f, -0.15f), P(0.f, 0.3f), P(0.42f, -0.15f) });
		Path({ P(-0.45f, 0.6f), P(0.45f, 0.6f) });
		Path({ P(-0.95f, 0.95f), P(0.95f, 0.95f) });
	}
	else if (Icon == TEXT("Encore"))
	{
		for (const float X : { -0.5f, 0.f, 0.5f }) { Arc(P(X, 0.f), 0.55f, 0.f, 1.f); }
	}
	else if (Icon == TEXT("Overgrowth"))
	{
		// En spire med to blader, og roetter.
		Path({ P(0.f, 0.4f), P(0.f, -0.35f) });
		Path({ P(0.f, -0.1f), P(-0.75f, -0.35f), P(-0.8f, -0.85f), P(-0.2f, -0.65f), P(0.f, -0.1f) });
		Path({ P(0.f, -0.35f), P(0.6f, -0.45f), P(0.8f, -1.f), P(0.2f, -0.85f), P(0.f, -0.35f) });
		Path({ P(-0.9f, 0.9f), P(-0.45f, 0.45f), P(0.f, 0.4f), P(0.45f, 0.45f), P(0.9f, 0.9f) });
		Path({ P(0.f, 0.4f), P(0.f, 1.f) });
	}
	else if (Icon == TEXT("Harvest"))
	{
		Arc(P(0.f, 0.f), 0.26f, 0.f, 1.f);
		for (int32 Petal = 0; Petal < 6; ++Petal)
		{
			const float Angle = Petal * UE_PI / 3.f;
			Arc(P(FMath::Sin(Angle), FMath::Cos(Angle)) * 0.65f, 0.34f, 0.f, 1.f);
		}
	}
	else if (Icon == TEXT("WildfireDash"))
	{
		// En flamme med fart bak.
		Path({ P(-0.1f, 0.8f), P(0.35f, 0.75f), P(0.8f, 0.3f), P(0.75f, -0.2f), P(0.4f, -0.05f), P(0.55f, -0.9f), P(-0.05f, -0.35f), P(-0.25f, 0.3f), P(-0.1f, 0.8f) });
		Path({ P(-1.f, -0.3f), P(-0.45f, -0.3f) });
		Path({ P(-1.f, 0.2f), P(-0.55f, 0.2f) });
		Path({ P(-0.9f, 0.7f), P(-0.4f, 0.7f) });
	}
	else if (Icon == TEXT("Flashpoint"))
	{
		TArray<FVector2f> Star;
		for (int32 Corner = 0; Corner <= 16; ++Corner)
		{
			const float Angle = Corner * UE_PI / 8.f;
			Star.Add(Center + P(FMath::Sin(Angle), -FMath::Cos(Angle)) * (Radius * (Corner % 2 == 0 ? 1.05f : 0.5f)));
		}
		Stroke(Pen, Star, Tint, Thickness);
		Arc(P(0.f, 0.f), 0.2f, 0.f, 1.f);
	}
	else if (Icon == TEXT("SafeGarden"))
	{
		// Et hjerte med en ring av hage rundt.
		Path({ P(0.f, 0.5f), P(-0.45f, 0.05f), P(-0.42f, -0.28f), P(-0.18f, -0.38f), P(0.f, -0.15f), P(0.18f, -0.38f), P(0.42f, -0.28f), P(0.45f, 0.05f), P(0.f, 0.5f) });
		for (int32 Part = 0; Part < 6; ++Part) { Arc(P(0.f, 0.f), 1.f, Part / 6.f + 0.03f, Part / 6.f + 0.13f); }
	}
	else if (Icon == TEXT("GoldenHour"))
	{
		// En virvel: bred oeverst og smal nederst.
		Path({ P(-0.95f, -0.85f), P(0.f, -0.65f), P(0.95f, -0.85f) });
		Path({ P(-0.7f, -0.35f), P(0.05f, -0.15f), P(0.75f, -0.35f) });
		Path({ P(-0.45f, 0.15f), P(0.05f, 0.3f), P(0.5f, 0.15f) });
		Path({ P(-0.2f, 0.6f), P(0.05f, 0.7f), P(0.28f, 0.6f) });
		Path({ P(0.05f, 0.7f), P(0.f, 1.05f) });
	}
	else if (Icon == TEXT("Drizzle"))
	{
		// En draape og regn.
		Path({ P(0.f, -0.9f), P(0.45f, 0.f), P(0.35f, 0.45f), P(0.f, 0.62f), P(-0.35f, 0.45f), P(-0.45f, 0.f), P(0.f, -0.9f) });
		for (const float X : { -0.85f, 0.85f }) { Path({ P(X, -0.35f), P(X, 0.25f) }); }
	}
	else if (Icon == TEXT("Stillwater"))
	{
		// En ring med stille vann i.
		Arc(P(0.f, 0.f), 1.f, 0.f, 1.f);
		for (const float Y : { -0.22f, 0.22f }) { Path({ P(-0.6f, Y), P(-0.3f, Y - 0.14f), P(0.f, Y), P(0.3f, Y + 0.14f), P(0.6f, Y) }); }
	}
	else if (Icon == TEXT("FirstFrost"))
	{
		for (int32 Ray = 0; Ray < 6; ++Ray)
		{
			const float Angle = Ray * UE_PI / 3.f;
			const P Out(FMath::Sin(Angle), -FMath::Cos(Angle));
			const P Side(-Out.Y, Out.X);
			Path({ P(0.f, 0.f), Out });
			Path({ Out * 0.85f + Side * 0.25f, Out * 0.58f, Out * 0.85f - Side * 0.25f });
		}
	}
	else if (Icon == TEXT("Nightfall"))
	{
		// En vifte.
		Arc(P(0.f, 0.75f), 1.6f, -0.15f, 0.15f);
		for (const float X : { -1.f, -0.5f, 0.f, 0.5f, 1.f }) { Path({ P(0.f, 0.75f), P(X * 1.28f, -0.85f + 0.65f * X * X) }); }
	}
	else if (Icon == TEXT("BorrowedTime"))
	{
		// Et timeglass.
		Path({ P(-0.6f, -0.9f), P(0.6f, -0.9f), P(0.55f, -0.5f), P(0.08f, 0.f), P(0.55f, 0.5f), P(0.6f, 0.9f), P(-0.6f, 0.9f), P(-0.55f, 0.5f), P(-0.08f, 0.f), P(-0.55f, -0.5f), P(-0.6f, -0.9f) });
		Path({ P(-0.25f, 0.7f), P(0.f, 0.45f), P(0.25f, 0.7f) });
	}
	else if (Icon == TEXT("Midnight"))
	{
		// En klokke med begge viserne paa tolv.
		Arc(P(0.f, 0.f), 1.f, 0.f, 1.f);
		Path({ P(0.f, 0.f), P(0.f, -0.72f) });
		Path({ P(-0.16f, -0.45f), P(0.f, -0.72f), P(0.16f, -0.45f) });
		for (const float Hour : { 0.25f, 0.5f, 0.75f }) { Arc(P(0.f, 0.f), 0.78f, Hour - 0.012f, Hour + 0.012f); }
	}
	else if (Icon == TEXT("LongStroke"))
	{
		// Et penselstroek.
		Path({ P(-0.95f, 0.45f), P(-0.45f, -0.2f), P(0.1f, 0.05f), P(0.95f, -0.65f), P(0.35f, 0.4f), P(-0.3f, 0.3f), P(-0.95f, 0.45f) });
		Path({ P(-0.7f, 0.85f), P(0.f, 0.65f), P(0.75f, 0.2f) });
	}
	else if (Icon == TEXT("SecondDraft"))
	{
		// Hun og kopien bak.
		Arc(P(-0.3f, -0.5f), 0.32f, 0.f, 1.f);
		Path({ P(-0.85f, 0.9f), P(-0.7f, 0.1f), P(-0.3f, -0.1f), P(0.1f, 0.1f), P(0.25f, 0.9f), P(-0.85f, 0.9f) });
		Arc(P(0.4f, -0.5f), 0.32f, -0.1f, 0.6f);
		Path({ P(0.45f, -0.1f), P(0.8f, 0.1f), P(0.95f, 0.9f), P(0.5f, 0.9f) });
	}
	else if (Icon == TEXT("FinalPage"))
	{
		// En side med en strek over.
		Path({ P(-0.65f, -0.95f), P(0.3f, -0.95f), P(0.65f, -0.6f), P(0.65f, 0.95f), P(-0.65f, 0.95f), P(-0.65f, -0.95f) });
		for (const float Y : { -0.4f, 0.45f }) { Path({ P(-0.35f, Y), P(0.35f, Y) }); }
		Path({ P(-1.f, 0.35f), P(1.f, -0.3f) });
	}
	else if (Icon == TEXT("Skull"))
	{
		Arc(P(0.f, -0.15f), 0.85f, -0.36f, 0.36f);
		Path({ P(-0.62f, 0.42f), P(-0.4f, 0.55f), P(-0.4f, 0.95f), P(0.4f, 0.95f), P(0.4f, 0.55f), P(0.62f, 0.42f) });
		for (const float X : { -0.32f, 0.32f }) { Arc(P(X, -0.05f), 0.2f, 0.f, 1.f); }
	}
	else if (Icon == TEXT("Bell"))
	{
		Path({ P(-0.95f, 0.6f), P(-0.7f, 0.3f), P(-0.62f, -0.3f), P(-0.36f, -0.72f), P(0.f, -0.86f), P(0.36f, -0.72f), P(0.62f, -0.3f), P(0.7f, 0.3f), P(0.95f, 0.6f), P(-0.95f, 0.6f) });
		Path({ P(-0.25f, 0.85f), P(0.f, 1.f), P(0.25f, 0.85f) });
	}
	else if (Icon == TEXT("Charge"))
	{
		for (const float X : { -0.8f, -0.1f, 0.6f }) { Path({ P(X - 0.2f, -0.7f), P(X + 0.4f, 0.f), P(X - 0.2f, 0.7f) }); }
	}
	else if (Icon == TEXT("Rings"))
	{
		Arc(P(0.f, 0.f), 0.4f, 0.12f, 0.88f);
		Arc(P(0.f, 0.f), 0.95f, 0.08f, 0.92f);
	}
	else if (Icon == TEXT("Spiral"))
	{
		for (int32 Arm = 0; Arm < 3; ++Arm)
		{
			TArray<FVector2f> Points;
			for (int32 Step = 0; Step <= 10; ++Step)
			{
				const float Far = 0.1f * Step;
				const float Angle = UE_TWO_PI * (Arm / 3.f + 0.3f * Far);
				Points.Add(Center + P(FMath::Sin(Angle), -FMath::Cos(Angle)) * Far * Radius);
			}
			Stroke(Pen, Points, Tint, Thickness);
		}
	}
	else if (Icon == TEXT("Moth"))
	{
		Path({ P(0.f, -0.5f), P(0.f, 0.8f) });
		for (const float Side : { -1.f, 1.f })
		{
			Path({ P(0.f, -0.1f), P(Side, -0.8f), P(Side * 0.85f, 0.1f), P(0.f, 0.25f), P(Side * 0.6f, 0.8f), P(0.f, 0.5f) });
			Path({ P(0.f, -0.5f), P(Side * 0.3f, -0.95f) });
		}
	}
	else if (Icon == TEXT("Flag"))
	{
		Path({ P(-0.55f, 1.f), P(-0.55f, -0.95f), P(0.75f, -0.5f), P(-0.55f, -0.05f) });
	}
	else if (Icon == TEXT("Check"))
	{
		Path({ P(-0.9f, 0.f), P(-0.25f, 0.7f), P(0.9f, -0.7f) });
	}
	else if (Icon == TEXT("Lantern"))
	{
		Path({ P(-0.5f, -0.55f), P(0.5f, -0.55f), P(0.75f, 0.2f), P(0.5f, 0.8f), P(-0.5f, 0.8f), P(-0.75f, 0.2f), P(-0.5f, -0.55f) });
		Path({ P(-0.3f, -0.55f), P(0.f, -1.05f), P(0.3f, -0.55f) });
		Path({ P(0.f, -0.1f), P(0.22f, 0.2f), P(0.f, 0.5f), P(-0.22f, 0.2f), P(0.f, -0.1f) });
		Path({ P(0.f, 0.8f), P(0.f, 1.15f) });
	}
	else if (Icon == TEXT("Chest"))
	{
		Path({ P(-1.f, -0.1f), P(-1.f, 0.8f), P(1.f, 0.8f), P(1.f, -0.1f), P(-1.f, -0.1f), P(-0.8f, -0.75f), P(0.8f, -0.75f), P(1.f, -0.1f) });
		Path({ P(0.f, -0.32f), P(0.24f, -0.02f), P(0.f, 0.32f), P(-0.24f, -0.02f), P(0.f, -0.32f) });
	}
	else
	{
		DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius * 0.6f, Tint);
	}
}
