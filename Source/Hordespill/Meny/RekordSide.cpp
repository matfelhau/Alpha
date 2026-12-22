#include "RekordSide.h"

#include "../GameText.h"
#include "../HordeRoster.h"
#include "FiendeRamme.h"
#include "MenyFigurer.h"
#include "MenyStil.h"
#include "RekordVisning.h"
#include "RundeTegning.h"
#include "RundeVisning.h"

using namespace MenyStil;
using RundeTegning::EAlign;
using RundeTegning::FPen;
using RundeTegning::Measure;
using RundeTegning::Put;

namespace
{
	/** Tittelen med streken under. */
	void DrawTitle(const FPen& Pen, const TCHAR* Title, float Width)
	{
		Put(Pen, Title, Heading(48.f, 40), RekordSide::Left, 102.f, EAlign::Left, Cream());
		DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(RekordSide::Left + 7.f, 156.f), 7.f, Gold(Pen.Fade));
		DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(RekordSide::Left + 22.f, 155.f), FVector2f(Width, 1.5f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
	}

	/** Som Fit, men med vanlig skrift. */
	FSlateFontInfo FitBody(const FString& Line, float Size, float Width)
	{
		float Tall = 0.f;
		const float Wide = Measure(Line, Body(Size), Tall);
		return Body(Wide > Width ? Size * Width / Wide : Size);
	}

	void DrawVeil(const FPen& Pen, float From, float To, float Strength)
	{
		DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(From, 0.f), FVector2f(To - From, Pen.H), Ink(Strength * Pen.Fade), Ink(0.f), true);
	}

	/** En lang tekst faar mindre skrift, saa den aldri gaar utenfor Width. */
	FSlateFontInfo Fit(const FString& Line, float Size, float Width)
	{
		float Tall = 0.f;
		const float Wide = Measure(Line, Heading(Size, 0), Tall);
		return Heading(Wide > Width ? Size * Width / Wide : Size, 0);
	}

	FLinearColor TintOf(FName Id)
	{
		const FHordeCharacter* Character = UHordeRoster::Get().Find(Id);
		return MenyFigurer::GetTint(Character ? Character->Element : EHordeElement::Fire);
	}

	FString ElementOf(FName Id)
	{
		const FHordeCharacter* Character = UHordeRoster::Get().Find(Id);
		return MenyFigurer::GetElementName(Character ? Character->Element : EHordeElement::Fire);
	}
}

int32 RekordSide::GetFirstRow(int32 Marked, int32 Count)
{
	return FMath::Clamp(Marked - NumRows + 1, 0, FMath::Max(0, Count - NumRows));
}

float RekordSide::GetCardWidth(int32 Count)
{
	return Count > 0 ? (1720.f - CardGap * (Count - 1)) / Count : 0.f;
}

void RekordSide::DrawRecords(const FPen& Pen, const FRekordVisning& View, int32 Marked)
{
	constexpr float Solid = 1080.f;
	const float Right = Left + RowWidth;
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Solid, Pen.H), Ink(0.88f * Pen.Fade));
	DrawVeil(Pen, Solid, Solid + 360.f, 0.88f);
	DrawTitle(Pen, GameText::Records, RowWidth - 22.f);
	if (View.Runs <= 0)
	{
		Put(Pen, GameText::NoRuns, Body(21.f), Left, 260.f, EAlign::Left, Cream(0.85f));
		return;
	}

	Put(Pen, GameText::LongestRun, Body(18.f), Left + 2.f, 209.f, EAlign::Left, Cream(0.8f));
	const FString Time = RundeTekst::Countdown(FMath::FloorToInt32(View.Longest.Seconds));
	const float TimeWide = Put(Pen, Time, Fit(Time, 118.f, 430.f), Left, 314.f, EAlign::Left, Gold());
	const float Beside = Left + TimeWide + 56.f;
	const FString Who = Rekordtekst::GetCharacter(View.Longest.Character);
	DrawElement(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Beside + 20.f, 282.f), 20.f, ElementOf(View.Longest.Character), TintOf(View.Longest.Character).CopyWithNewOpacity(Pen.Fade));
	Put(Pen, Who, Body(18.f, EWeight::Medium), Beside + 52.f, 282.f, EAlign::Left, Cream());
	Put(Pen, GameText::LevelNumber(View.Longest.Level), Body(16.f), Beside, 330.f, EAlign::Left, Cream(0.8f));
	Put(Pen, RundeTekst::Grouped(View.Longest.Kills) + TEXT(" ") + GameText::KillsAfter, Body(16.f), Beside, 364.f, EAlign::Left, Cream(0.8f));
	// Den samme bossen kan falle flere ganger i en runde, men staar her en gang.
	TArray<FString> Beaten;
	for (const FRekordFiende& Enemy : View.Enemies)
	{
		if (View.Longest.Bosses.Contains(RecordRules::GetKey(Enemy.Kind))) { Beaten.Add(Rekordtekst::GetName(Enemy.Kind)); }
	}
	for (int32 Index = 0; Index < FMath::Min(Beaten.Num(), 3); ++Index)
	{
		const float Y = 282.f + 40.f * Index;
		RundeTegning::DrawIcon(Pen, TEXT("Check"), FVector2f(Right - 10.f, Y), 9.f, Gold(Pen.Fade), 2.6f);
		Put(Pen, Beaten[Index], Heading(19.f, 20), Right - 34.f, Y, EAlign::Right, Cream());
	}

	struct FNumber
	{
		FString Value;
		const TCHAR* Label;
	};
	const FNumber Numbers[] = {
		{ RundeTekst::Grouped(View.Runs), GameText::Runs },
		{ Rekordtekst::Played(View.Seconds), GameText::Played },
		{ RundeTekst::Grouped(View.Kills), GameText::Kills },
		{ RundeTekst::Grouped(View.Bosses), GameText::BossesDefeated } };
	float X = Left;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Numbers); ++Index)
	{
		if (Index > 0)
		{
			DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(X, 454.f), FVector2f(1.5f, 84.f), Gold(0.4f * Pen.Fade));
			X += 36.f;
		}
		const float Wide = Put(Pen, Numbers[Index].Value, Heading(39.f, 0), X, 480.f, EAlign::Left, Cream());
		const float Below = Put(Pen, Numbers[Index].Label, Body(16.f), X + 1.f, 530.f, EAlign::Left, Cream(0.8f));
		X += FMath::Max3(Wide, Below, 60.f) + 46.f;
	}

	constexpr float AtRuns = 620.f;
	constexpr float AtBest = 800.f;
	constexpr float AtKills = 950.f;
	const float AtBosses = Right - 20.f;
	constexpr float Header = 620.f;
	Put(Pen, GameText::Characters, Heading(21.f, 30), Left, Header, EAlign::Left, Gold());
	Put(Pen, GameText::Runs, Body(15.f), AtRuns, Header + 2.f, EAlign::Right, Cream(0.75f));
	Put(Pen, GameText::BestTime, Body(15.f), AtBest, Header + 2.f, EAlign::Right, Cream(0.75f));
	Put(Pen, GameText::Kills, Body(15.f), AtKills, Header + 2.f, EAlign::Right, Cream(0.75f));
	Put(Pen, GameText::Bosses, Body(15.f), AtBosses, Header + 2.f, EAlign::Right, Cream(0.75f));
	DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, RowTop - 13.f), FVector2f(RowWidth, 1.5f), Gold(0.4f * Pen.Fade));

	const int32 First = GetFirstRow(Marked, View.Figures.Num());
	for (int32 Index = First; Index < FMath::Min(First + NumRows, View.Figures.Num()); ++Index)
	{
		const FRekordFigur& Entry = View.Figures[Index];
		const FMenyFigur& Figure = MenyFigurer::All()[Entry.Figure];
		const float Top = RowTop + RowHeight * (Index - First);
		const float Middle = Top + RowHeight * 0.5f;
		const FLinearColor Tint = TintOf(Figure.Id);
		const bool bMarked = Index == Marked;
		if (bMarked)
		{
			DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(Left, Top), FVector2f(RowWidth, RowHeight), Gold(0.3f * Pen.Fade), Gold(0.08f * Pen.Fade), true);
			for (const float Edge : { Top, Top + RowHeight - 1.5f }) { DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left, Edge), FVector2f(RowWidth, 1.5f), Gold(0.6f * Pen.Fade)); }
		}
		DrawElement(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 42.f, Middle), 25.f, ElementOf(Figure.Id), Tint.CopyWithNewOpacity(Pen.Fade));
		Put(Pen, Figure.Name, Heading(22.f, 10), Left + 90.f, Middle - 5.f, EAlign::Left, bMarked ? Gold() : Cream());
		// Streken viser rundene mot den mest spilte.
		constexpr float Bar = 270.f;
		const float Share = static_cast<float>(Entry.Record.Runs) / FMath::Max(1, View.Figures[0].Record.Runs);
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 90.f, Top + RowHeight - 12.f), FVector2f(Bar, 3.f), Cream(0.14f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(Left + 90.f, Top + RowHeight - 12.f), FVector2f(Bar * Share, 3.f), Tint.CopyWithNewOpacity(Pen.Fade));
		const FSlateFontInfo Bold = Body(18.f, EWeight::SemiBold);
		Put(Pen, RundeTekst::Grouped(Entry.Record.Runs), Bold, AtRuns, Middle, EAlign::Right, Cream());
		Put(Pen, RundeTekst::Countdown(FMath::FloorToInt32(Entry.Record.Best)), Bold, AtBest, Middle, EAlign::Right, Cream());
		Put(Pen, RundeTekst::Grouped(Entry.Record.Kills), Bold, AtKills, Middle, EAlign::Right, Cream());
		Put(Pen, RundeTekst::Grouped(Entry.Record.Bosses), Bold, AtBosses, Middle, EAlign::Right, Cream());
	}

	if (!View.Figures.IsValidIndex(Marked)) { return; }
	// Navnet under figuren til hoeyre.
	const float Under = Pen.W * 0.8f;
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(0.f, Pen.H - 300.f), FVector2f(Pen.W, 300.f), Ink(0.f), Ink(0.85f * Pen.Fade), false);
	if (Marked == 0) { Put(Pen, GameText::MostPlayed, Body(16.f, EWeight::Medium), Under, Pen.H - 142.f, EAlign::Center, Gold()); }
	Put(Pen, MenyFigurer::All()[View.Figures[Marked].Figure].Name, Heading(37.f, 20), Under, Pen.H - 96.f, EAlign::Center, Cream());
}

void RekordSide::DrawFieldGuide(const FPen& Pen, const FRekordVisning& View, int32 Marked)
{
	if (!View.Enemies.IsValidIndex(Marked)) { return; }
	const FRekordFiende& Enemy = View.Enemies[Marked];
	constexpr float Column = 620.f;
	const float Right = Pen.W - 100.f;
	const float Start = Right - Column;

	// Engen er lys rundt fienden, og flatene med tekst er tette.
	DrawVeil(Pen, 0.f, 420.f, 0.45f);
	DrawGradient(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Start - 170.f, 0.f), FVector2f(130.f, Pen.H), Ink(0.f), Ink(0.92f * Pen.Fade), true);
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f(Start - 40.f, 0.f), FVector2f(Pen.W - Start + 40.f, Pen.H), Ink(0.92f * Pen.Fade));
	constexpr float Shade = 780.f;
	constexpr float Dark = 960.f;
	DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, Shade), FVector2f(Pen.W, Dark - Shade), Ink(0.f), Ink(0.88f * Pen.Fade), false);
	DrawBox(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(0.f, Dark), FVector2f(Pen.W, FMath::Max(0.f, Pen.H - Dark)), Ink(0.88f * Pen.Fade));

	Put(Pen, GameText::FieldGuide, Heading(58.f, 40), Left, 122.f, EAlign::Left, Cream());
	DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 7.f, 190.f), 8.f, Gold(Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Left + 20.f, 189.f), FVector2f(420.f, 2.f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
	if (!Enemy.bMet)
	{
		// Rammen bak en kjent fiende staar i verdenen, se AFiendeModell. Her er det ingen modell, saa den tegnes paa flaten.
		const FVector2f Frame(Pen.W * 0.5f * (1.f + static_cast<float>(FiendeRamme::Shot.Y)), FiendeRamme::CenterY);
		DrawDiamond(Pen.Out, Pen.Layer + 1, Pen.Geometry, Frame, FiendeRamme::InnerRadius, Ink(0.6f * Pen.Fade));
		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Frame, FiendeRamme::Radius, Gold(0.8f * Pen.Fade), 2.f);
		DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Frame, FiendeRamme::InnerRadius, Gold(0.35f * Pen.Fade), 1.5f);
		Put(Pen, TEXT("?"), Heading(170.f, 0), Frame.X, Frame.Y, EAlign::Center, Gold());
	}

	const bool bBoss = EnemyKinds::IsBoss(Enemy.Kind);
	Put(Pen, bBoss ? GameText::BossLabel : GameText::Enemy, Body(21.f, EWeight::Medium), Start + 2.f, 97.f, EAlign::Left, Gold());
	Put(Pen, Enemy.Name, Fit(Enemy.Name, 64.f, Column), Start - 3.f, 162.f, EAlign::Left, Cream());
	Put(Pen, Enemy.Text, FitBody(Enemy.Text, 21.f, Column), Start, 239.f, EAlign::Left, Cream(0.92f));
	DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Start + 7.f, 282.f), 8.f, Gold(Pen.Fade));
	DrawGradient(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Start + 20.f, 281.f), FVector2f(Column - 20.f, 2.f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
	if (Enemy.bMet)
	{
		const FString Count = RundeTekst::Grouped(Enemy.Kills);
		const float Wide = Put(Pen, Count, Fit(Count, 99.f, 240.f), Start - 2.f, 395.f, EAlign::Left, Gold());
		const float At = Start + FMath::Max(Wide, 130.f) + 46.f;
		Put(Pen, GameText::Defeated, Body(23.f, EWeight::SemiBold), At, 351.f, EAlign::Left, Cream());
		for (int32 Index = 0; Index < RecordRules::NumMarks; ++Index)
		{
			const FVector2f Center(Right - 12.f - 34.f * (RecordRules::NumMarks - 1 - Index), 349.f);
			if (Index < Enemy.Marks) { DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, 7.f, Gold(Pen.Fade)); }
			DrawDiamondLine(Pen.Out, Pen.Layer + 2, Pen.Geometry, Center, 11.f, Gold((Index < Enemy.Marks ? 1.f : 0.6f) * Pen.Fade), 1.5f);
		}
		const float Share = Enemy.NextMark > 0 ? static_cast<float>(Enemy.Kills) / Enemy.NextMark : 1.f;
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(At, 384.f), FVector2f(Right - At, 9.f), Cream(0.2f * Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, FVector2f(At, 384.f), FVector2f((Right - At) * FMath::Clamp(Share, 0.f, 1.f), 9.f), Gold(Pen.Fade));
		const FString Next = Enemy.NextMark > 0 ? GameText::ToNextMark(RundeTekst::Grouped(Enemy.NextMark - Enemy.Kills)) : FString(GameText::AllMarks);
		Put(Pen, Next, FitBody(Next, 18.5f, Right - At), At, 425.f, EAlign::Left, Cream(0.86f));
		for (int32 Index = 0; Index < Enemy.Facts.Num(); ++Index)
		{
			const float Y = 523.f + 64.f * Index;
			Put(Pen, Enemy.Facts[Index].Key, Body(20.f), Start, Y, EAlign::Left, Cream(0.86f));
			Put(Pen, Enemy.Facts[Index].Value, Body(21.5f, EWeight::SemiBold), Right, Y, EAlign::Right, Cream());
			DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(Start, Y + 28.f), FVector2f(Column, 1.5f), Gold(0.35f * Pen.Fade));
		}
	}

	const float CardWide = GetCardWidth(View.Enemies.Num());
	for (int32 Index = 0; Index < View.Enemies.Num(); ++Index)
	{
		const FRekordFiende& Card = View.Enemies[Index];
		const bool bMarked = Index == Marked;
		const float Lift = bMarked ? CardLift : 0.f;
		const FVector2f Place(Left + (CardWide + CardGap) * Index, CardTop - Lift);
		const FVector2f Size(CardWide, CardHeight + 2.f * Lift);
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, Place, Size, Ink((bMarked ? 1.f : 0.9f) * Pen.Fade));
		DrawGradient(Pen.Out, Pen.Layer + 3, Pen.Geometry, Place, FVector2f(Size.X, Size.Y * 0.65f), Gold((bMarked ? 0.36f : 0.09f) * Pen.Fade), Gold(0.f), false);
		const float Line = bMarked ? 3.f : 1.5f;
		const FLinearColor Border = Gold((bMarked ? 1.f : 0.4f) * Pen.Fade);
		DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, Place, FVector2f(Size.X, Line), Border);
		DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, Place + FVector2f(0.f, Size.Y - Line), FVector2f(Size.X, Line), Border);
		DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, Place, FVector2f(Line, Size.Y), Border);
		DrawBox(Pen.Out, Pen.Layer + 3, Pen.Geometry, Place + FVector2f(Size.X - Line, 0.f), FVector2f(Line, Size.Y), Border);

		const float Middle = Place.X + CardWide * 0.5f;
		const FString Kills = Card.bMet ? RundeTekst::Grouped(Card.Kills) : FString(TEXT("?"));
		Put(Pen, Card.Name, Body(18.f, EWeight::Medium), Middle, CardTop + 34.f, EAlign::Center, !Card.bMet ? Cream(0.55f) : bMarked ? Gold() : Cream());
		Put(Pen, Kills, Fit(Kills, 31.5f, CardWide - 24.f), Middle, CardTop + 76.f, EAlign::Center, Card.bMet ? Cream() : Cream(0.55f));
		for (int32 Mark = 0; Card.bMet && Mark < RecordRules::NumMarks; ++Mark)
		{
			const FVector2f Center(Middle + 24.f * (Mark - 0.5f * (RecordRules::NumMarks - 1)), CardTop + 123.f);
			if (Mark < Card.Marks) { DrawDiamond(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, 6.f, Gold(Pen.Fade)); }
			DrawDiamondLine(Pen.Out, Pen.Layer + 3, Pen.Geometry, Center, 8.f, Gold((Mark < Card.Marks ? 1.f : 0.5f) * Pen.Fade), 1.2f);
		}
	}
}
