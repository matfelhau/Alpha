#include "SNextGoals.h"

#include "GoalDrawing.h"
#include "GoalText.h"
#include "InputCoreTypes.h"
#include "../Meny/MenyStil.h"

using namespace MenyStil;
using namespace RundeTegning;

namespace NextGoalsPriv
{
	constexpr float Width = 560.f;
	constexpr float FirstRow = 104.f;
	constexpr float RowStep = 148.f;
	constexpr float TextLeft = 166.f;
	constexpr float TextWidth = Width - TextLeft - 40.f;
}

using namespace NextGoalsPriv;

void SNextGoals::Construct(const FArguments& Args)
{
	OnRead = Args._OnRead;
	OnOpen = Args._OnOpen;
}

int32 SNextGoals::FindRow(int32 NumRows, const FVector2f& Place)
{
	const int32 Row = FMath::FloorToInt32((Place.Y - FirstRow) / RowStep);
	return Row >= 0 && Row < NumRows && Place.X >= 0.f && Place.X <= Width ? Row : INDEX_NONE;
}

int32 SNextGoals::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const TArray<FNextGoal> Rows = OnRead.IsBound() ? OnRead.Execute() : TArray<FNextGoal>();
	if (Rows.Num() == 0) { return Layer; }
	const float Fade = Style.GetColorAndOpacityTint().A;
	const float Height = FirstRow + RowStep * Rows.Num() + 12.f;
	GoalDrawing::DrawPanel(FPen{ Out, Layer, Geometry, Width, Height, Fade }, FVector2f(Width, Height), 0.f);
	const FPen Pen{ Out, Layer + 3, Geometry, Width, Height, Fade };
	Put(Pen, GoalText::AlmostThere, Heading(28.f, 20), 40.f, 60.f, EAlign::Left, Gold());
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const FNextGoal& Row = Rows[Index];
		const float Middle = FirstRow + RowStep * (Index + 0.5f);
		GoalDrawing::DrawBadge(Pen, Row.Icon, FVector2f(90.f, Middle), 50.f, Gold(), false);
		Put(Pen, Row.Name, GoalDrawing::Fit(Row.Name, Heading(21.f, 10), TextWidth), TextLeft, Middle - 32.f, EAlign::Left, Cream());
		GoalDrawing::DrawProgress(Pen, FVector2f(TextLeft, Middle - 6.f), FVector2f(TextWidth, 10.f), Row.Progress, Gold());
		Put(Pen, Row.Count, Body(15.75f, EWeight::Medium), TextLeft, Middle + 30.f, EAlign::Left, Cream(0.85f));
	}
	return Layer + 8;
}

FReply SNextGoals::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() == EKeys::LeftMouseButton && OnRead.IsBound())
	{
		const TArray<FNextGoal> Rows = OnRead.Execute();
		const int32 Row = FindRow(Rows.Num(), FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())));
		if (Row != INDEX_NONE) { OnOpen.ExecuteIfBound(Rows[Row]); }
	}
	// SMenyRot tar resten, saa menyen beholder tastaturet.
	return FReply::Unhandled();
}

FCursorReply SNextGoals::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	const int32 NumRows = OnRead.IsBound() ? OnRead.Execute().Num() : 0;
	return FindRow(NumRows, FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()))) != INDEX_NONE ? FCursorReply::Cursor(EMouseCursor::Hand) : FCursorReply::Unhandled();
}
