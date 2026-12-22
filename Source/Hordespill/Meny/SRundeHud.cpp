#include "SRundeHud.h"

#include "../GameText.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "Rendering/DrawElements.h"
#include "RundeTegning.h"
#include "RundeTreff.h"
#include "RundeVisning.h"

namespace RundeHudPriv
{
	using namespace MenyStil;
	using namespace RundeTegning;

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

	const FLinearColor Alarm(FColor(0xFF, 0x5A, 0x5F));

	void DrawNumbers(const FPen& Pen, const FRundeVisning& View)
	{
		if (View.Numbers.Num() == 0) { return; }
		// De store til slutt, saa de aldri dekkes av de smaa.
		for (const ESkadetall Sort : { ESkadetall::Burn, ESkadetall::Small, ESkadetall::Big })
		{
			const bool bBig = Sort == ESkadetall::Big;
			FSlateFontInfo Font = Body(bBig ? 36.f : Sort == ESkadetall::Burn ? 16.f : 22.f, EWeight::SemiBold);
			const FLinearColor Tint = bBig ? FLinearColor(FColor(0xFF, 0xD7, 0x74)) : Sort == ESkadetall::Burn ? FLinearColor(FColor(0xFF, 0xB2, 0x7F)) : Cream();
			for (const FRundeTall& Number : View.Numbers)
			{
				if (Number.Sort != Sort) { continue; }
				Font.OutlineSettings = FFontOutlineSettings(bBig ? 3 : 2, Ink(0.9f * Number.Shown * Pen.Fade));
				const float X = Number.Place.X * Pen.W + 14.f * Number.Side;
				const float Y = Number.Place.Y * Pen.H - 10.f - 38.f * Number.Rise;
				Put(Pen, FString::FromInt(Number.Amount), Font, X, Y, EAlign::Center, Tint.CopyWithNewOpacity(Number.Shown), false);
			}
		}
	}

	/** Buer rundt spilleren mot dem som traff, og tapet over hodet. */
	void DrawHits(const FPen& Pen, const FRundeVisning& View)
	{
		constexpr float Radius = 150.f;
		const FVector2f Center(View.Player.X * Pen.W, View.Player.Y * Pen.H);
		for (const FRundeMerke& Mark : View.Marks)
		{
			const float Wide = FMath::Lerp(0.5f, 0.85f, Mark.Weight);
			TArray<FVector2f> Points;
			for (int32 Step = 0; Step <= 16; ++Step)
			{
				const float Angle = Mark.Angle + Wide * (Step / 16.f - 0.5f);
				Points.Add(Center + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle) * RundeFare::Flat) * Radius);
			}
			const float Thick = FMath::Lerp(7.f, 13.f, Mark.Weight);
			Stroke(Pen, Points, Ink(0.5f * Mark.Shown * Pen.Fade), Thick + 5.f);
			Stroke(Pen, Points, Alarm.CopyWithNewOpacity(Mark.Shown * Pen.Fade), Thick);
		}
		if (View.LostShown <= 0.f || View.Lost <= 0) { return; }
		FSlateFontInfo Font = Body(30.f, EWeight::SemiBold);
		Font.OutlineSettings = FFontOutlineSettings(3, Ink(0.9f * View.LostShown * Pen.Fade));
		// Stiger mens det toner ut.
		Put(Pen, GameText::Lost(View.Lost), Font, Center.X - 55.f, Center.Y - 100.f - 24.f * (1.f - View.LostShown), EAlign::Center, FLinearColor(FColor(0xFF, 0x7A, 0x78)).CopyWithNewOpacity(View.LostShown), false);
	}

	void DrawArrows(const FPen& Pen, const FRundeVisning& View)
	{
		const FVector2f Player(View.Player.X * Pen.W, View.Player.Y * Pen.H);
		for (const FRundePil& Arrow : View.Arrows)
		{
			constexpr float Radius = 48.f;
			const FVector2f Center = RundePil::GetPlace(Player, Arrow.Direction, Pen.W, Pen.H);
			const FLinearColor Tint = Arrow.Tint.CopyWithNewOpacity(Pen.Fade);
			DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center, Radius, Ink(0.94f * Pen.Fade));
			DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Tint, 2.6f);
			DrawIcon(Pen, Arrow.Icon, Center, 19.f, Tint, 2.6f);

			const FVector2f Ahead = Arrow.Direction;
			const FVector2f Across(-Ahead.Y, Ahead.X);
			const FVector2f Tip = Center + Ahead * (Radius + 36.f);
			auto Head = [&](float Size, const FLinearColor& Color, float Thickness)
			{
				auto At = [&](float X, float Y) { return Tip + (Ahead * X + Across * Y) * Size; };
				Stroke(Pen, { At(14.f, 0.f), At(-8.f, 17.f), At(-3.f, 0.f), At(-8.f, -17.f), At(14.f, 0.f), At(-8.f, 17.f) }, Color, Thickness);
			};
			Head(1.f, Ink(0.9f * Pen.Fade), 8.f);
			// To streker inni hverandre fyller hele spissen.
			Head(0.85f, Tint, 4.f);
			Head(0.4f, Tint, 6.f);

			// Teksten staar paa siden bort fra pilspissen.
			const float Under = Ahead.Y > 0.5f ? -1.f : 1.f;
			const float First = Center.Y + Under * (Radius + (Under > 0.f ? 30.f : 58.f));
			Put(Pen, Arrow.Name, Heading(18.75f, 20), Center.X, First, EAlign::Center, Cream());
			Put(Pen, GameText::Meters(Arrow.Meters), Body(16.5f, EWeight::SemiBold), Center.X, First + 30.f, EAlign::Center, Arrow.Tint);
		}
	}

	/** Liv, nivaa, EXP, element og evner, nederst i midten. */
	void DrawCluster(const FPen& Pen, const FRundeVisning& View)
	{
		constexpr float Width = 420.f;
		const float X = Pen.W * 0.5f;
		const float Y = Pen.H - 100.f;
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
		if (View.Low > 0.f)
		{
			// Den ytterste er svakest, saa rammen ser ut til aa gloede.
			for (int32 Ring = 0; Ring < 3; ++Ring)
			{
				const float Out = 5.f + 2.f * Ring;
				const FVector2f A = Bar - FVector2f(Out, Out);
				const FVector2f B = Bar + FVector2f(Width + Out, 22.f + Out);
				Stroke(Pen, { A, FVector2f(B.X, A.Y), B, FVector2f(A.X, B.Y), A }, Alarm.CopyWithNewOpacity(View.Low * Pen.Fade / (1.f + 1.6f * Ring)), 2.5f);
			}
			Put(Pen, GameText::LowHealth, Heading(25.5f, 30), X, Y - 112.f, EAlign::Center, FLinearColor(FColor(0xFF, 0xB3, 0xAE)).CopyWithNewOpacity(View.Low));
		}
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
	Layers = Args._Layers;
	SetVisibility(EVisibility::HitTestInvisible);
}

int32 SRundeHud::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	using namespace RundeHudPriv;
	const FVector2f Size = Geometry.GetLocalSize();
	if (!View || View->Shown <= 0.f || Size.X < 1.f || Size.Y < 1.f) { return Layer; }
	const float Scale = FMath::Clamp(FMath::Min(Size.X / 1920.f, Size.Y / 1080.f), 0.3f, 4.f);
	const FGeometry Page = Geometry.MakeChild(Size / Scale, FSlateLayoutTransform(Scale));
	// Det som hoerer til verden, ligger under resten av skjermen.
	const FPen World{ Out, Layer, Page, Size.X / Scale, Size.Y / Scale, View->Shown };
	// Tallene og buene bruker de fem foerste.
	constexpr int32 Own = 5;
	const int32 Above = FRundeLagListe::Draw(Layers.Under, FPen{ Out, Layer + Own, Page, World.W, World.H, World.Fade }, *View);
	const FPen Pen{ Out, Above, Page, World.W, World.H, World.Fade };

	DrawNumbers(World, *View);
	DrawHits(World, *View);
	DrawVeils(Pen);
	DrawCluster(Pen, *View);
	DrawPowerups(Pen, *View);
	DrawArrows(Pen, *View);
	Put(Pen, RundeTekst::Clock(View->RunTime), Body(40.5f, EWeight::Medium, 30), Pen.W * 0.5f, 47.f, EAlign::Center, Cream());
	if (View->BossShown > 0.f) { DrawBoss(Pen, *View); }
	else { DrawTimeline(Pen, View->Timeline); }

	const float Kills = Put(Pen, RundeTekst::Grouped(View->Kills), Body(21.f, EWeight::SemiBold), Pen.W - 48.f, 60.f, EAlign::Right, Cream());
	DrawIcon(Pen, TEXT("Skull"), FVector2f(Pen.W - 48.f - Kills - 28.f, 60.f), 12.5f, Gold(Pen.Fade), 2.1f);
	if (View->Fps > 0) { Put(Pen, GameText::Fps(View->Fps), Body(10.f), Pen.W - 16.f, Pen.H - 14.f, EAlign::Right, Cream(0.6f)); }
	return FRundeLagListe::Draw(Layers.Over, FPen{ Out, Above + 6, Page, Pen.W, Pen.H, Pen.Fade }, *View);
}
