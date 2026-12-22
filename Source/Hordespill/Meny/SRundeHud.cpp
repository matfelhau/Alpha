#include "SRundeHud.h"

#include "../GameText.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "RundeVisning.h"

namespace RundeHudPriv
{
	using namespace MenyStil;

	enum class EAlign : uint8 { Left, Center, Right };

	/** Det alle delene tegnes med. Maalene er ved 1920 x 1080, og W og H er stoerrelsen etter skalering. */
	struct FPen
	{
		FSlateWindowElementList& Out;
		int32 Layer;
		const FGeometry& Geometry;
		float W;
		float H;
		float Fade;
	};

	float Measure(const FString& Line, const FSlateFontInfo& Font, float& OutHeight)
	{
		const FVector2f Size = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Line, Font);
		OutHeight = Size.Y;
		return Size.X;
	}

	/** Y er midten av linja. Gir bredden, saa mer tekst kan foelge etter. */
	float Put(const FPen& Pen, const FString& Line, const FSlateFontInfo& Font, float X, float Y, EAlign Align, const FLinearColor& Tint)
	{
		float Height = 0.f;
		const float Width = Measure(Line, Font, Height);
		const float Left = Align == EAlign::Left ? X : Align == EAlign::Right ? X - Width : X - Width * 0.5f;
		const FVector2f Size(Width, Height);
		const FVector2f Place(Left, Y - Height * 0.5f);
		FSlateDrawElement::MakeText(Pen.Out, Pen.Layer + 3, Pen.Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Place + FVector2f(0.f, 1.5f))), Line, Font, ESlateDrawEffect::None, Ink(0.6f * Tint.A * Pen.Fade));
		FSlateDrawElement::MakeText(Pen.Out, Pen.Layer + 4, Pen.Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Place)), Line, Font, ESlateDrawEffect::None, Tint.CopyWithNewOpacity(Tint.A * Pen.Fade));
		return Width;
	}

	void Stroke(const FPen& Pen, const TArray<FVector2f>& Points, const FLinearColor& Tint, float Thickness)
	{
		FSlateDrawElement::MakeLines(Pen.Out, Pen.Layer + 2, Pen.Geometry.ToPaintGeometry(), Points, ESlateDrawEffect::None, Tint, true, Thickness);
	}

	/** Tegnene som bare brukes under runden. Radius er halve hoeyden. */
	void DrawIcon(const FPen& Pen, FName Icon, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness)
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
		else if (Icon == TEXT("Skull"))
		{
			Arc(P(0.f, -0.15f), 0.85f, -0.36f, 0.36f);
			Path({ P(-0.62f, 0.42f), P(-0.4f, 0.55f), P(-0.4f, 0.95f), P(0.4f, 0.95f), P(0.4f, 0.55f), P(0.62f, 0.42f) });
			for (const float X : { -0.32f, 0.32f }) { Arc(P(X, -0.05f), 0.2f, 0.f, 1.f); }
		}
		else
		{
			DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius * 0.6f, Tint);
		}
	}

	void DrawVeils(const FPen& Pen)
	{
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, 210.f), Ink(0.8f * Pen.Fade), Ink(0.f), false);
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Pen.H - 250.f), FVector2f(Pen.W, 250.f), Ink(0.f), Ink(0.88f * Pen.Fade), false);
	}

	void DrawAbility(const FPen& Pen, const FRundeEvne& Ability, const FVector2f& Center, const FLinearColor& Tint)
	{
		constexpr float Radius = 56.f;
		const bool bReady = Ability.IsReady();
		const FLinearColor Fill = bReady ? FMath::Lerp(Ink(), Tint, 0.16f) : Ink();
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Fill.CopyWithNewOpacity(0.94f * Pen.Fade));
		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Tint.CopyWithNewOpacity((bReady ? 1.f : 0.3f) * Pen.Fade), bReady ? 3.f : 2.f);
		DrawIcon(Pen, Ability.Icon, Center, Radius * 0.42f, Tint.CopyWithNewOpacity((bReady ? 1.f : 0.28f) * Pen.Fade), 3.4f);
		if (bReady)
		{
			DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius + 9.f, Tint.CopyWithNewOpacity(0.45f * Pen.Fade), 1.5f);
		}
		else
		{
			const TArray<FVector2f> Border = RundeForm::GetBorder(Center, Radius, Ability.GetProgress());
			if (Border.Num() > 1) { Stroke(Pen, Border, Tint.CopyWithNewOpacity(Pen.Fade), 4.4f); }
			Put(Pen, FString::FromInt(Ability.GetSeconds()), Body(26.f, EWeight::SemiBold), Center.X, Center.Y, EAlign::Center, Cream());
		}
		const FVector2f Key(Center.X, Center.Y + 72.f);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Key - FVector2f(15.f, 13.f), FVector2f(30.f, 26.f), Gold(0.75f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Key - FVector2f(13.5f, 11.5f), FVector2f(27.f, 23.f), Ink(Pen.Fade));
		Put(Pen, Ability.Key, Body(13.f, EWeight::SemiBold), Key.X, Key.Y, EAlign::Center, Gold());
	}

	/** Liv, nivaa, EXP, element og evner, nederst i midten. */
	void DrawCluster(const FPen& Pen, const FRundeVisning& View)
	{
		constexpr float Width = 420.f;
		const float X = Pen.W * 0.5f;
		const float Y = Pen.H - 86.f;
		const float Left = X - Width * 0.5f;
		const FLinearColor Tint = MenyFigurer::GetTint(View.Element);

		for (int32 Index = 0; Index < View.Abilities.Num(); ++Index)
		{
			// Annenhver til venstre og hoeyre for linjene.
			const float Side = Index % 2 == 0 ? -1.f : 1.f;
			DrawAbility(Pen, View.Abilities[Index], FVector2f(X + Side * (Width * 0.5f + 86.f + 150.f * (Index / 2)), Y - 4.f), Tint);
		}
		DrawElement(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X, Y - 52.f), 31.f, MenyFigurer::GetElementName(View.Element), Tint.CopyWithNewOpacity(Pen.Fade));

		Put(Pen, GameText::LevelNumber(View.Level), Heading(21.f, 20), Left, Y - 28.f, EAlign::Left, Gold());
		const FSlateFontInfo Small = Body(17.25f);
		const float Max = Put(Pen, FString::Printf(TEXT(" / %d"), FMath::RoundToInt32(View.MaxHealth)), Small, Left + Width, Y - 28.f, EAlign::Right, Cream(0.75f));
		Put(Pen, FString::FromInt(RundeTekst::Health(View.Health, View.MaxHealth)), Body(17.25f, EWeight::SemiBold), Left + Width - Max, Y - 28.f, EAlign::Right, Cream());

		// Liv: gullkant, moerk bunn, etterslepet og selve livet.
		const float Whole = FMath::Max(1.f, View.MaxHealth);
		const FVector2f Bar(Left, Y - 6.f);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Bar, FVector2f(Width, 22.f), Gold(0.8f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Bar + FVector2f(1.5f, 1.5f), FVector2f(Width - 3.f, 19.f), Ink(Pen.Fade));
		const FVector2f Inner = Bar + FVector2f(4.f, 4.f);
		constexpr float InnerWidth = Width - 8.f;
		const float Filled = InnerWidth * FMath::Clamp(View.Health / Whole, 0.f, 1.f);
		const float Trailing = InnerWidth * FMath::Clamp(View.TrailHealth / Whole, 0.f, 1.f);
		if (Trailing > Filled) { DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, Inner, FVector2f(Trailing, 14.f), Gold(Pen.Fade)); }
		if (Filled > 0.f)
		{
			const float White = 0.7f * View.Flash;
			const FLinearColor Top = FMath::Lerp(FLinearColor(FColor(0xF0, 0x70, 0x5F)), Cream(), White).CopyWithNewOpacity(Pen.Fade);
			const FLinearColor Bottom = FMath::Lerp(FLinearColor(FColor(0xC9, 0x3F, 0x45)), Cream(), White).CopyWithNewOpacity(Pen.Fade);
			DrawGradient(Pen.Out, Pen.Layer + 4, Pen.Geometry, Inner, FVector2f(Filled, 14.f), Top, Bottom, false);
		}

		const FLinearColor Blue(FColor(0x6F, 0xA8, 0xFF));
		const FVector2f Exp(Left, Y + 25.f);
		const float Reached = Width * FMath::Clamp(FMath::Max(View.Exp, View.LevelFlash), 0.f, 1.f);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Exp - FVector2f(1.f, 1.f), FVector2f(Width + 2.f, 10.f), Blue.CopyWithNewOpacity(0.45f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Exp, FVector2f(Width, 8.f), Ink(Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, Exp, FVector2f(Reached, 8.f), FMath::Lerp(Blue, Gold(), View.LevelFlash).CopyWithNewOpacity(Pen.Fade));
		DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, Exp + FVector2f(Reached, 4.f), 7.f, Blue.CopyWithNewOpacity(Pen.Fade));
		DrawDiamond(Pen.Out, Pen.Layer + 4, Pen.Geometry, Exp + FVector2f(Reached, 4.f), 5.f, FLinearColor(FColor(0xDC, 0xE9, 0xFF)).CopyWithNewOpacity(Pen.Fade));
	}

	void DrawPowerups(const FPen& Pen, const FRundeVisning& View)
	{
		for (int32 Index = 0; Index < View.Powerups.Num(); ++Index)
		{
			const FRundePowerup& Powerup = View.Powerups[Index];
			const FLinearColor Tint = (Powerup.bElement ? MenyFigurer::GetTint(View.Element) : Gold()).CopyWithNewOpacity(Pen.Fade);
			const float X = 76.f + 92.f * Index;
			DrawUpgrade(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X, 62.f), 36.f, Powerup.Icon, Tint);
			DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X - 42.f, 105.f), FVector2f(84.f, 20.f), Ink(0.62f * Pen.Fade));
			for (int32 Pip = 0; Pip < 5; ++Pip)
			{
				const FVector2f Center(X - 32.f + 16.f * Pip, 115.f);
				if (Pip < Powerup.Level) { DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, 5.5f, Tint); }
				else { DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, 5.5f, Gold(0.6f * Pen.Fade), 1.2f); }
			}
		}
	}

	void DrawTimeline(const FPen& Pen, const FRundeTidslinje& Timeline)
	{
		const FRundeBoss* Next = Timeline.GetNext();
		if (!Next) { return; }
		constexpr float Width = 400.f;
		const float X = Pen.W * 0.5f;
		const float Left = X - Width * 0.5f;
		constexpr float Y = 98.f;
		const float Now = Width * Timeline.GetProgress();
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left - 1.f, Y - 3.f), FVector2f(Width + 2.f, 6.f), Ink(0.9f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Y - 1.f), FVector2f(Width, 2.f), Gold(0.45f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Y - 2.f), FVector2f(Now, 4.f), Gold(Pen.Fade));
		for (const FRundeBoss& Boss : Timeline.GetBosses())
		{
			const FVector2f Center(Left + Width * Timeline.GetPlace(Boss.Time), Y);
			DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, 11.f, Ink(Pen.Fade));
			DrawDiamondLine(Pen.Out, Pen.Layer + 4, Pen.Geometry, Center, 11.f, Gold(Pen.Fade), 2.f);
			DrawDiamond(Pen.Out, Pen.Layer + 4, Pen.Geometry, Center, 5.f, Gold(Pen.Fade));
		}
		DrawDiamond(Pen.Out, Pen.Layer + 4, Pen.Geometry, FVector2f(Left + Now, Y), 5.f, Cream(Pen.Fade));
		Put(Pen, RundeTekst::Countdown(FMath::RoundToInt32(Timeline.GetBosses().Last().Time)), Body(15.f), Left + Width + 26.f, Y, EAlign::Left, Cream(0.85f));

		// Navnet, «in» og nedtellingen, midtstilt samlet.
		const FSlateFontInfo NameFont = Heading(17.25f, 20);
		const FSlateFontInfo WordFont = Body(15.75f);
		const FSlateFontInfo CountFont = Body(16.5f, EWeight::SemiBold);
		const FString Word = GameText::BossIn;
		const FString Count = RundeTekst::Countdown(Timeline.GetSecondsToNext());
		constexpr float Gap = 9.f;
		constexpr float LineY = 129.f;
		float Ignored = 0.f;
		float At = X - 0.5f * (Measure(Next->Name, NameFont, Ignored) + Measure(Word, WordFont, Ignored) + Measure(Count, CountFont, Ignored) + 2.f * Gap);
		At += Put(Pen, Next->Name, NameFont, At, LineY, EAlign::Left, Cream()) + Gap;
		At += Put(Pen, Word, WordFont, At, LineY, EAlign::Left, Cream(0.85f)) + Gap;
		Put(Pen, Count, CountFont, At, LineY, EAlign::Left, Gold());
	}

	void DrawBoss(const FPen& Pen, const FRundeVisning& View)
	{
		constexpr float Width = 640.f;
		constexpr float Top = 126.f;
		const float Fade = Pen.Fade * View.BossShown;
		const float Left = (Pen.W - Width) * 0.5f;
		Put(Pen, View.BossName, Heading(20.f, 30), Pen.W * 0.5f, 102.f, EAlign::Center, Gold(View.BossShown));
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left - 4.f, Top - 4.f), FVector2f(Width + 8.f, 22.f), Gold(0.8f * Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left - 2.5f, Top - 2.5f), FVector2f(Width + 5.f, 19.f), Ink(Fade));
		if (View.BossTrail > View.BossHealth) { DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Left, Top), FVector2f(Width * View.BossTrail, 14.f), Gold(Fade)); }
		if (View.BossHealth > 0.f)
		{
			DrawGradient(Pen.Out, Pen.Layer + 4, Pen.Geometry, FVector2f(Left, Top), FVector2f(Width * View.BossHealth, 14.f), FLinearColor(FColor(0xF0, 0x70, 0x5F)).CopyWithNewOpacity(Fade), FLinearColor(FColor(0xC9, 0x3F, 0x45)).CopyWithNewOpacity(Fade), false);
		}
		// Under dette merket blir den farligere.
		DrawBox(Pen.Out, Pen.Layer + 5, Pen.Geometry, FVector2f(Pen.W * 0.5f - 1.f, Top - 2.f), FVector2f(2.f, 18.f), Gold(Fade));
	}
}

void SRundeHud::Construct(const FArguments& Args, const TSharedRef<const FRundeVisning>& InView)
{
	View = InView;
	SetVisibility(EVisibility::HitTestInvisible);
}

int32 SRundeHud::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	using namespace RundeHudPriv;
	const FVector2f Size = Geometry.GetLocalSize();
	if (!View || View->Shown <= 0.f || Size.X < 1.f || Size.Y < 1.f) { return Layer; }
	const float Scale = FMath::Clamp(FMath::Min(Size.X / 1920.f, Size.Y / 1080.f), 0.3f, 4.f);
	const FGeometry Page = Geometry.MakeChild(Size / Scale, FSlateLayoutTransform(Scale));
	const FPen Pen{ Out, Layer, Page, Size.X / Scale, Size.Y / Scale, View->Shown };

	DrawVeils(Pen);
	DrawCluster(Pen, *View);
	DrawPowerups(Pen, *View);
	Put(Pen, RundeTekst::Clock(View->RunTime), Body(40.5f, EWeight::Medium, 30), Pen.W * 0.5f, 47.f, EAlign::Center, Cream());
	if (View->BossShown > 0.f) { DrawBoss(Pen, *View); }
	else { DrawTimeline(Pen, View->Timeline); }

	const float Kills = Put(Pen, RundeTekst::Grouped(View->Kills), Body(21.f, EWeight::SemiBold), Pen.W - 48.f, 60.f, EAlign::Right, Cream());
	DrawIcon(Pen, TEXT("Skull"), FVector2f(Pen.W - 48.f - Kills - 28.f, 60.f), 12.5f, Gold(Pen.Fade), 2.1f);
	if (View->Fps > 0) { Put(Pen, GameText::Fps(View->Fps), Body(10.f), Pen.W - 16.f, Pen.H - 14.f, EAlign::Right, Cream(0.6f)); }
	return Layer + 6;
}
