#include "SRundeHud.h"

#include "../GameText.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "Rendering/DrawElements.h"
#include "RundeRo.h"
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
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Pen.H - 285.f), FVector2f(Pen.W, 285.f), Ink(0.f), Ink(0.88f * Pen.Fade), false);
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
		if (Ability.Pulse >= 0.f)
		{
			// Trekker seg sammen og treffer kanten paa slaget.
			DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius + 34.f * (1.f - Ability.Pulse), Cream((0.2f + 0.8f * Ability.Pulse) * Pen.Fade), 2.f);
		}
		if (!Ability.Badge.IsEmpty())
		{
			const FVector2f Badge = Center + FVector2f(42.f, -42.f);
			DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, Badge, 27.f, Ink(Pen.Fade));
			DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Badge, 27.f, Tint.CopyWithNewOpacity(Pen.Fade), 2.f);
			Put(Pen, Ability.Badge, Body(16.f, EWeight::SemiBold), Badge.X, Badge.Y, EAlign::Center, Cream());
		}
		const FVector2f Key(Center.X, Center.Y + 72.f);
		const FSlateFontInfo KeyFont = Body(13.f, EWeight::SemiBold);
		float Ignored = 0.f;
		const float KeyWidth = FMath::Max(30.f, Measure(Ability.Key, KeyFont, Ignored) + 16.f);
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, Key - FVector2f(0.5f * KeyWidth, 13.f), FVector2f(KeyWidth, 26.f), Gold(0.75f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Key - FVector2f(0.5f * KeyWidth - 1.5f, 11.5f), FVector2f(KeyWidth - 3.f, 23.f), Ink(Pen.Fade));
		Put(Pen, Ability.Key, KeyFont, Key.X, Key.Y, EAlign::Center, Gold());
	}

	const FLinearColor Alarm(FColor(0xFF, 0x5A, 0x5F));
	const FLinearColor Fresh(FColor(0x94, 0xE0, 0x9A));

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
		if (View.HealedShown > 0.f && View.Healed > 0)
		{
			// Paa motsatt side av tapet, saa begge kan staa samtidig.
			FSlateFontInfo Gain = Body(30.f, EWeight::SemiBold);
			Gain.OutlineSettings = FFontOutlineSettings(3, Ink(0.9f * View.HealedShown * Pen.Fade));
			Put(Pen, GameText::Gained(View.Healed), Gain, Center.X + 60.f, Center.Y - 100.f - 24.f * View.HealedRise, EAlign::Center, Fresh.CopyWithNewOpacity(View.HealedShown), false);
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
		TArray<FVector2f, TInlineAllocator<4>> Taken;
		for (const FRundePil& Arrow : View.Arrows)
		{
			constexpr float Radius = 48.f;
			const FVector2f Center = RundePil::Separate(RundePil::GetPlace(Player, Arrow.Direction, Pen.W, Pen.H), Arrow.Direction, Taken);
			Taken.Add(Center);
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

	/** Liv, element og evner, midt over EXP-linja. */
	void DrawCluster(const FPen& Pen, const FRundeVisning& View)
	{
		constexpr float Width = 420.f;
		const float X = Pen.W * 0.5f;
		const float Y = Pen.H - 137.f;
		const float Left = X - Width * 0.5f;
		const FLinearColor Tint = MenyFigurer::GetTint(View.Element);

		for (int32 Index = 0; Index < View.Abilities.Num(); ++Index)
		{
			// Annenhver til venstre og hoeyre for linjene.
			const float Side = Index % 2 == 0 ? -1.f : 1.f;
			DrawAbility(Pen, View.Abilities[Index], FVector2f(X + Side * (Width * 0.5f + 86.f + 150.f * (Index / 2)), Y - 4.f), Tint);
		}
		DrawElement(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X, Y - 52.f), 31.f, MenyFigurer::GetElementName(View.Element), Tint.CopyWithNewOpacity(Pen.Fade));

		Put(Pen, GameText::Health, Heading(21.f, 20), Left, Y - 28.f, EAlign::Left, Gold());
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
		const float Settled = InnerWidth * FMath::Clamp(FMath::Min(View.SettledHealth, View.Health) / Whole, 0.f, 1.f);
		if (Filled - Settled > 0.5f)
		{
			// Det hun nettopp fikk. Det roede tar igjen etter hvert.
			const FVector2f New = Inner + FVector2f(Settled, 0.f);
			DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, New - FVector2f(3.f, 3.f), FVector2f(Filled - Settled + 6.f, 20.f), Fresh.CopyWithNewOpacity(0.35f * Pen.Fade));
			DrawGradient(Pen.Out, Pen.Layer + 4, Pen.Geometry, New, FVector2f(Filled - Settled, 14.f), FLinearColor(FColor(0xA6, 0xEB, 0xA4)).CopyWithNewOpacity(Pen.Fade), FLinearColor(FColor(0x62, 0xBF, 0x66)).CopyWithNewOpacity(Pen.Fade), false);
		}
		if (Settled > 0.f)
		{
			const float White = 0.7f * View.Flash;
			const FLinearColor Top = FMath::Lerp(FLinearColor(FColor(0xF0, 0x70, 0x5F)), Cream(), White).CopyWithNewOpacity(Pen.Fade);
			const FLinearColor Bottom = FMath::Lerp(FLinearColor(FColor(0xC9, 0x3F, 0x45)), Cream(), White).CopyWithNewOpacity(Pen.Fade);
			DrawGradient(Pen.Out, Pen.Layer + 4, Pen.Geometry, Inner, FVector2f(FMath::Min(Filled, Settled), 14.f), Top, Bottom, false);
		}
	}

	/** Hele bredden nederst, med nivaaet i midten. Lyser opp naar neste nivaa er naer. */
	void DrawExp(const FPen& Pen, const FRundeVisning& View)
	{
		constexpr float Left = 48.f;
		constexpr float Tall = 14.f;
		const float Width = Pen.W - 2.f * Left;
		const float Top = Pen.H - 38.f;
		const float Glow = FMath::Max(RundeExp::GetNear(View.Exp), View.LevelFlash);
		const FLinearColor Blue(FColor(0x6F, 0xA8, 0xFF));
		const float Reached = Width * FMath::Clamp(FMath::Max(View.Exp, View.LevelFlash), 0.f, 1.f);
		for (int32 Ring = 1; Glow > 0.f && Ring <= 4; ++Ring)
		{
			// Lagt oppaa hverandre blir de lysest naermest linja.
			const FVector2f Out(3.f * Ring, 3.f * Ring);
			DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Left, Top) - Out, FVector2f(Reached, Tall) + Out * 2.f, FMath::Lerp(Blue, Gold(), View.LevelFlash).CopyWithNewOpacity(0.16f * Glow * Pen.Fade));
		}
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left - 1.f, Top - 1.f), FVector2f(Width + 2.f, Tall + 2.f), Blue.CopyWithNewOpacity(0.45f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Top), FVector2f(Width, Tall), Ink(Pen.Fade));
		if (Reached > 0.f)
		{
			const FLinearColor From = FMath::Lerp(FLinearColor(FColor(0x3F, 0x78, 0xDC)), Gold(), View.LevelFlash);
			const FLinearColor To = FMath::Lerp(FMath::Lerp(Blue, FLinearColor(FColor(0xA8, 0xCC, 0xFF)), Glow), Gold(), View.LevelFlash);
			DrawGradient(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Left, Top), FVector2f(Reached, Tall), From.CopyWithNewOpacity(Pen.Fade), To.CopyWithNewOpacity(Pen.Fade), true);
		}
		const FVector2f Center(Pen.W * 0.5f, Top + Tall * 0.5f - 6.f);
		// Hele ruteren skal vaere innenfor skjermen.
		constexpr float Radius = 35.f;
		FPen Above = Pen;
		Above.Layer += 3;
		DrawDiamond(Above.Out, Above.Layer + 1, Above.Geometry, Center, Radius, Ink(Pen.Fade));
		DrawDiamondLine(Above.Out, Above.Layer + 2, Above.Geometry, Center, Radius, FMath::Lerp(Blue, Gold(), View.LevelFlash).CopyWithNewOpacity(Pen.Fade), 2.5f);
		Put(Above, FString::FromInt(View.Level), Body(25.f, EWeight::SemiBold), Center.X, Center.Y, EAlign::Center, Cream());
		Put(Pen, GameText::ExpToGo(View.ExpLeft), Body(15.f, EWeight::SemiBold), Left + Width, Top - 20.f, EAlign::Right, FLinearColor(FColor(0xC4, 0xD8, 0xFF)));
	}

	void DrawPowerups(const FPen& Pen, const FRundeVisning& View)
	{
		for (int32 Index = 0; Index < View.Powerups.Num(); ++Index)
		{
			const FRundePowerup& Powerup = View.Powerups[Index];
			const FLinearColor Tint = (Powerup.bElement ? MenyFigurer::GetTint(View.Element) : Gold()).CopyWithNewOpacity(Pen.Fade);
			// Tettere naar raden er full, saa den ikke naar bort i livlinja til bossen.
			const float Apart = View.Powerups.Num() > 6 ? 80.f : 92.f;
			const float X = 76.f + Apart * Index;
			DrawUpgrade(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X, 62.f), 36.f, Powerup.Icon, Tint);
			DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(X - 0.5f * (Apart - 8.f), 105.f), FVector2f(Apart - 8.f, 20.f), Ink(0.62f * Pen.Fade));
			for (int32 Pip = 0; Pip < 5; ++Pip)
			{
				const FVector2f Center(X + (Apart - 28.f) * 0.25f * (Pip - 2), 115.f);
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

	/** Navn, livlinje med faser, og prosent, oeverst i midten. */
	void DrawBoss(const FPen& Pen, const FRundeBosslinje& Boss)
	{
		constexpr float Width = 700.f;
		constexpr float Top = 84.f;
		constexpr float Tall = 12.f;
		const float Fade = Pen.Fade * Boss.Shown;
		const float Left = (Pen.W - Width) * 0.5f;
		Put(Pen, Boss.Name, Heading(34.f, 30), Pen.W * 0.5f, 42.f, EAlign::Center, Cream(Boss.Shown));
		DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left - 3.5f, Top - 3.5f), FVector2f(Width + 7.f, Tall + 7.f), Gold(0.8f * Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left - 2.f, Top - 2.f), FVector2f(Width + 4.f, Tall + 4.f), Ink(Fade));
		if (Boss.Trail > Boss.Health) { DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Left, Top), FVector2f(Width * Boss.Trail, Tall), Cream(0.9f * Fade)); }
		if (Boss.Health > 0.f)
		{
			DrawGradient(Pen.Out, Pen.Layer + 4, Pen.Geometry, FVector2f(Left, Top), FVector2f(Width * Boss.Health, Tall), FLinearColor(FColor(0xFF, 0xD9, 0x8C)).CopyWithNewOpacity(Fade), FLinearColor(FColor(0xD9, 0x9A, 0x3E)).CopyWithNewOpacity(Fade), false);
		}
		for (const float Mark : Boss.Marks)
		{
			// Fylt naar fasen er naadd.
			const FVector2f Center(Left + Width * Mark, Top + Tall * 0.5f);
			DrawDiamond(Pen.Out, Pen.Layer + 5, Pen.Geometry, Center, 13.f, Ink(Fade));
			DrawDiamondLine(Pen.Out, Pen.Layer + 6, Pen.Geometry, Center, 13.f, Gold(Fade), 2.f);
			if (Boss.Health < Mark) { DrawDiamond(Pen.Out, Pen.Layer + 6, Pen.Geometry, Center, 6.f, Cream(Fade)); }
		}
		Put(Pen, GameText::BossPhase(Boss.Phase, Boss.GetPhases()), Body(16.5f), Left, 122.f, EAlign::Left, Cream(Boss.Shown));
		Put(Pen, FString::Printf(TEXT("%d%%"), Boss.GetPercent()), Body(16.5f, EWeight::SemiBold), Left + Width, 122.f, EAlign::Right, Gold(Boss.Shown));
	}

	/** Tegnet og navnet paa angrepet, ved siden av bossen. */
	void DrawAttack(const FPen& Pen, const FRundeBosslinje& Boss)
	{
		if (Boss.AttackShown <= 0.f) { return; }
		const FSlateFontInfo Font = Heading(27.f, 30);
		constexpr float Radius = 36.f;
		constexpr float Tall = 60.f;
		float Ignored = 0.f;
		const float Wide = Measure(Boss.Attack, Font, Ignored) + 130.f;
		// Aldri over linjene oeverst og nederst, eller utenfor kanten.
		const FVector2f Center(
			FMath::Clamp(Boss.AttackPlace.X * Pen.W, 90.f, FMath::Max(90.f, Pen.W - Wide - 30.f)),
			FMath::Clamp(Boss.AttackPlace.Y * Pen.H, 210.f, FMath::Max(210.f, Pen.H - 326.f)));
		const float Fade = Pen.Fade * Boss.AttackShown;
		DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, Center - FVector2f(0.f, Tall * 0.5f), FVector2f(Wide, Tall), Ink(0.9f * Fade), Ink(0.f), true);
		DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, Radius, Ink(Fade));
		DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, Radius, Gold(Fade), 3.f);
		DrawIcon(Pen, Boss.AttackIcon, Center, 14.f, Gold(Fade), 2.4f);
		Put(Pen, Boss.Attack, Font, Center.X + Radius + 14.f, Center.Y, EAlign::Left, Cream(Boss.AttackShown));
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
	const FPen World{ Out, Layer, Page, Size.X / Scale, Size.Y / Scale, View->Shown * (1.f - View->Quiet) };
	// Tallene og buene bruker de fem foerste.
	constexpr int32 Own = 5;
	const int32 Above = FRundeLagListe::Draw(Layers.Under, FPen{ Out, Layer + Own, Page, World.W, World.H, View->Shown }, *View);
	const FPen Pen{ Out, Above, Page, World.W, World.H, World.Fade };

	DrawNumbers(World, *View);
	DrawHits(World, *View);
	// Det som blir borte naar det er rolig. Bossen, pilene og farene blir staaende.
	const FPen Quiet{ Out, Above, Page, Pen.W, Pen.H, Pen.Fade * View->Awake };
	if (Quiet.Fade > 0.f)
	{
		DrawVeils(Quiet);
		DrawCluster(Quiet, *View);
		DrawExp(Quiet, *View);
		DrawPowerups(Quiet, *View);
	}
	DrawArrows(Pen, *View);
	const FString Clock = RundeTekst::Clock(View->RunTime);
	const bool bBoss = View->Boss.Shown > 0.f;
	// Bossen overtar plassen i midten, og tiden flytter til hoeyre saa lenge den lever.
	if (bBoss)
	{
		Put(Pen, Clock, Body(28.f, EWeight::Medium, 30), Pen.W - 48.f, 40.f, EAlign::Right, Cream());
		DrawBoss(Pen, View->Boss);
		DrawAttack(Pen, View->Boss);
	}
	else
	{
		Put(Quiet, Clock, Body(40.5f, EWeight::Medium, 30), Pen.W * 0.5f, 47.f, EAlign::Center, Cream());
		DrawTimeline(Quiet, View->Timeline);
	}

	const float KillsY = bBoss ? 80.f : 60.f;
	const float Kills = Put(Quiet, RundeTekst::Grouped(View->Kills), Body(21.f, EWeight::SemiBold), Pen.W - 48.f, KillsY, EAlign::Right, Cream());
	DrawIcon(Quiet, TEXT("Skull"), FVector2f(Pen.W - 48.f - Kills - 28.f, KillsY), 12.5f, Gold(Quiet.Fade), 2.1f);
	if (View->Fps > 0) { Put(Pen, GameText::Fps(View->Fps), Body(10.f), Pen.W - 16.f, Pen.H - 14.f, EAlign::Right, Cream(0.6f)); }
	return FRundeLagListe::Draw(Layers.Over, FPen{ Out, Above + 8, Page, Pen.W, Pen.H, View->Shown }, *View);
}
