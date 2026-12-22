#include "RushDrawing.h"

#include "../Goals/GoalDrawing.h"
#include "../Meny/Figursider/SideTegning.h"
#include "../Meny/MenyStil.h"
#include "StoryDrawing.h"
#include "StoryPaint.h"
#include "StoryText.h"

using namespace MenyStil;
using namespace RundeTegning;
using namespace StoryPaint;

namespace RushDrawingPriv
{
	constexpr float Side = 100.f;
	constexpr float CardTop = 300.f;
	constexpr float CardHeight = 500.f;
	constexpr float CardGap = 24.f;
	constexpr float CardMost = 412.f;
	constexpr float StartTop = 880.f;
	const FVector2f StartSize(500.f, 100.f);

	constexpr float RowTop = 300.f;
	constexpr float RowWidth = 860.f;
	/** Radene og den samlede tiden staar over knappene. */
	constexpr float RowRoom = 440.f;

	constexpr float RunSolid = 340.f;
	constexpr float RunRowTop = 86.f;
	constexpr float RunRowStep = 42.f;

	void DrawCard(const FPen& Pen, const FRushBossView& Boss, const FSlateBrush* Picture)
	{
		const FVector2f Size(Pen.W, Pen.H);
		GoalDrawing::DrawPanel(Pen, Size, Boss.bMet ? 0.35f : 0.f);
		const FPen Over = Above(Pen, 3);
		const float Middle = Size.X * 0.5f;
		if (!Boss.bMet) { GoalDrawing::DrawBadge(Over, TEXT("Lock"), FVector2f(Middle, 170.f), 60.f, Gold(0.6f), false); }
		else if (Picture) { SideTegning::DrawWhole(Over, *Picture, FVector2f(Middle, 172.f), FVector2f(Size.X - 60.f, 280.f)); }
		Put(Over, Boss.Name, GoalDrawing::Fit(Boss.Name, Heading(33.f, 10), Size.X - 40.f), Middle, 376.f, EAlign::Center, Cream(Boss.bMet ? 1.f : 0.6f));
		if (!Boss.bMet) { return; }
		if (Boss.Best > 0.f) { Put(Over, StoryText::Clock(Boss.Best), Body(36.f, EWeight::SemiBold), Middle, 442.f, EAlign::Center, Gold()); }
		else { Put(Over, StoryText::NewBoss, Body(28.f, EWeight::SemiBold), Middle, 440.f, EAlign::Center, Gold()); }
	}

	void DrawRow(const FPen& Pen, const FRushDoneRow& Row, const FSlateBrush* Picture)
	{
		const FVector2f Size(Pen.W, Pen.H);
		const float Middle = Size.Y * 0.5f;
		const float Strong = Row.bDefeated ? 1.f : 0.55f;
		GoalDrawing::DrawPanel(Pen, Size, Row.IsBest() ? 0.8f : 0.f);
		const FPen Over = Above(Pen, 3);
		if (Picture) { SideTegning::DrawWhole(Over, *Picture, FVector2f(78.f, Middle), FVector2f(110.f, Size.Y - 14.f), 1.f, Strong); }
		Put(Over, Row.Name, GoalDrawing::Fit(Row.Name, Heading(31.f, 10), 440.f), 156.f, Middle, EAlign::Left, Cream(Strong));
		const float Right = Size.X - 34.f;
		const FLinearColor Tint = Row.IsBest() ? Gold() : Cream(0.8f);
		if (Row.Seconds <= 0.f) { Put(Over, Row.GetLine(), Body(20.f, EWeight::Medium), Right, Middle, EAlign::Right, Tint); return; }
		Put(Over, StoryText::Clock(Row.Seconds), Body(32.f, EWeight::SemiBold), Right, Middle - 14.f, EAlign::Right, Row.bDefeated ? Gold() : Cream(0.7f));
		Put(Over, Row.GetLine(), Body(16.5f, EWeight::Medium), Right, Middle + 25.f, EAlign::Right, Tint);
	}
}

using namespace RushDrawingPriv;

RushDrawing::FCard RushDrawing::GetCard(int32 Index, int32 Count, float Width)
{
	const float Fit = (Width - 2.f * Side - CardGap * (Count - 1)) / FMath::Max(1, Count);
	const float Wide = FMath::Min(CardMost, Fit);
	return { FVector2f(Side + (Wide + CardGap) * Index, CardTop), FVector2f(Wide, CardHeight) };
}

void RushDrawing::DrawPage(const FPen& Pen, const FRushView& View, FFindBoss FindBoss)
{
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(Pen.W, Pen.H), Ink(0.7f * Pen.Fade));
	const FPen Over = Above(Pen, 1);
	Put(Over, StoryText::BossRush, Heading(60.f, 10), Side, 102.f, EAlign::Left, Cream());
	DrawDiamond(Over.Out, Over.Layer, Over.Geometry, FVector2f(Side + 7.f, 181.f), 7.f, Gold(Pen.Fade));
	DrawGradient(Over.Out, Over.Layer, Over.Geometry, FVector2f(Side + 22.f, 180.f), FVector2f(820.f, 2.f), Gold(0.9f * Pen.Fade), Gold(0.f), true);
	Put(Over, StoryText::BossRushLine, Body(25.f), Side + 4.f, 230.f, EAlign::Left, Cream());
	for (int32 Index = 0; Index < View.Bosses.Num(); ++Index)
	{
		const FRushBossView& Boss = View.Bosses[Index];
		const FCard Card = GetCard(Index, View.Bosses.Num(), Pen.W);
		const FGeometry Place = Pen.Geometry.MakeChild(Card.Size, FSlateLayoutTransform(Card.Place));
		DrawCard(FPen{ Over.Out, Over.Layer, Place, Card.Size.X, Card.Size.Y, Pen.Fade }, Boss, Boss.bMet ? FindBoss(Boss.Key) : nullptr);
	}
	Put(Over, StoryText::BestRun, Body(22.f, EWeight::SemiBold), Side + 4.f, 868.f, EAlign::Left, Gold());
	if (View.Best > 0.f) { Put(Over, StoryText::Clock(View.Best), Body(56.f, EWeight::SemiBold), Side, 934.f, EAlign::Left, Gold()); }
	else { Put(Over, StoryText::NoBest, Heading(36.f, 10), Side + 2.f, 930.f, EAlign::Left, Gold(0.8f)); }
	DrawButton(Over, StoryText::Start, FVector2f(Pen.W - Side - StartSize.X, StartTop), StartSize, true);
}

bool RushDrawing::IsOverStart(float Width, const FVector2f& Place) { return IsInside(Place, Width - Side - StartSize.X, StartTop, StartSize.X, StartSize.Y); }

void RushDrawing::DrawDone(const FPen& Pen, const FRushDoneView& View, int32 Marked, FFindBoss FindBoss, const FSlateBrush& Starlight, float Time)
{
	DrawBox(Pen.Out, Pen.Layer, Pen.Geometry, FVector2f::ZeroVector, FVector2f(700.f, Pen.H), Ink(0.92f * Pen.Fade));
	Shade(Pen, 700.f, 0.f, 700.f, Pen.H, 0.92f, 0.f, true);
	const FPen Over = Above(Pen, 1);
	const FString Title = View.GetTitle();
	Put(Over, StoryText::BossRush, Body(30.f, EWeight::Medium), Side + 5.f, 110.f, EAlign::Left, Gold());
	Put(Over, Title, GoalDrawing::Fit(Title, Heading(62.f, 10), 1000.f), Side, 200.f, EAlign::Left, Cream());

	const float Step = FMath::Min(118.f, RowRoom / FMath::Max(1, View.Rows.Num()));
	for (int32 Index = 0; Index < View.Rows.Num(); ++Index)
	{
		// Radene kommer en etter en.
		const float In = FMath::Clamp((Time - 0.2f - 0.35f * Index) / 0.3f, 0.f, 1.f);
		if (In <= 0.f) { continue; }
		const FVector2f Size(RowWidth, Step - 14.f);
		const FGeometry Place = Pen.Geometry.MakeChild(Size, FSlateLayoutTransform(FVector2f(Side, RowTop + Step * Index)));
		DrawRow(FPen{ Over.Out, Over.Layer, Place, Size.X, Size.Y, Pen.Fade * In }, View.Rows[Index], FindBoss(View.Rows[Index].Key));
	}

	const float TotalY = RowTop + Step * View.Rows.Num() + 42.f;
	const FString Line = View.GetTotalLine();
	float Left = Side + 2.f;
	if (View.bCleared)
	{
		const FString Clock = StoryText::Clock(View.Total);
		const FSlateFontInfo Font = Body(50.f, EWeight::SemiBold);
		Put(Over, Clock, Font, Left, TotalY, EAlign::Left, Gold());
		Left += GetWidth(Clock, Font) + 32.f;
	}
	Put(Over, Line, Body(24.f, EWeight::Medium), Left, TotalY, EAlign::Left, View.bNewBest ? Gold() : Cream(0.9f));
	if (View.Starlight > 0) { GoalDrawing::DrawReward(Over, Starlight, View.Starlight, Side + RowWidth - 230.f, TotalY, 64.f, 1.f); }
	StoryDrawing::DrawDoneButtons(Over, Marked);
}

float RushDrawing::GetRunHeight(int32 NumRows) { return RunRowTop + RunRowStep * NumRows - 4.f; }

void RushDrawing::DrawRun(const FPen& Screen, const FRushRunView& View, float Top)
{
	const float Height = GetRunHeight(View.Rows.Num());
	const FGeometry Place = Screen.Geometry.MakeChild(FVector2f(StoryDrawing::GoalWidth, Height), FSlateLayoutTransform(FVector2f(0.f, Top)));
	const FPen Pen{ Screen.Out, Screen.Layer + 1, Place, StoryDrawing::GoalWidth, Height, Screen.Fade };
	DrawBox(Pen.Out, Pen.Layer - 1, Pen.Geometry, FVector2f::ZeroVector, FVector2f(RunSolid, Height), Ink(0.88f * Pen.Fade));
	Shade(Above(Pen, -1), RunSolid, 0.f, StoryDrawing::GoalWidth - RunSolid, Height, 0.88f, 0.f, true);
	Put(Pen, StoryText::BossRush, Body(20.f, EWeight::SemiBold), 44.f, 36.f, EAlign::Left, Gold());
	for (int32 Index = 0; Index < View.Rows.Num(); ++Index)
	{
		const FRushRunView::FRow& Row = View.Rows[Index];
		const float Y = RunRowTop + RunRowStep * Index;
		const FVector2f Center(56.f, Y);
		const bool bDone = Row.State == ERushRow::Defeated;
		const bool bNow = Row.State == ERushRow::Fighting;
		const FLinearColor Tint = bNow ? Cream() : Cream(bDone ? 0.85f : 0.55f);
		if (bDone) { DrawIcon(Above(Pen, 1), TEXT("Check"), Center, 10.f, Green(Pen.Fade), 2.4f); }
		else if (bNow) { DrawDiamond(Pen.Out, Pen.Layer, Pen.Geometry, Center, 9.f, Gold(Pen.Fade)); }
		else { DrawDiamondLine(Pen.Out, Pen.Layer, Pen.Geometry, Center, 9.f, Gold(0.5f * Pen.Fade), 1.4f); }
		Put(Pen, Row.Name, GoalDrawing::Fit(Row.Name, Heading(22.f, 10), 270.f), 86.f, Y, EAlign::Left, Tint);
		if (Row.State != ERushRow::Waiting) { Put(Pen, StoryText::Clock(Row.Seconds), Body(20.f, EWeight::SemiBold), 440.f, Y, EAlign::Right, bNow ? Gold() : Cream(0.85f)); }
	}
}
