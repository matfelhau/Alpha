#include "SGoalSide.h"

#include "GoalDrawing.h"
#include "GoalText.h"
#include "InputCoreTypes.h"
#include "../Meny/MenyStil.h"

using namespace MenyStil;
using namespace RundeTegning;

namespace GoalSidePriv
{
	constexpr float RowStep = 148.f;
	constexpr float RowHeight = 132.f;
	constexpr float Width = 1640.f;
	constexpr float TextLeft = 150.f;
	constexpr float BarWidth = 860.f;
	constexpr float PinX = 1064.f;
	constexpr float PinReach = 34.f;
	constexpr float ClaimLeft = 1160.f;
	constexpr float ClaimWidth = 240.f;
	constexpr float ClaimHeight = 72.f;
	constexpr float CountRight = ClaimLeft + ClaimWidth;
	constexpr float RewardLeft = 1450.f;

	void DrawClaim(const FPen& Pen, float Middle)
	{
		const float Top = Middle - ClaimHeight * 0.5f;
		DrawGradient(Pen.Out, Pen.Layer + 1, Pen.Geometry, FVector2f(ClaimLeft, Top), FVector2f(ClaimWidth, ClaimHeight), Gold(0.5f * Pen.Fade), Gold(0.22f * Pen.Fade), true);
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(ClaimLeft, Top), FVector2f(ClaimWidth, 1.5f), Gold(Pen.Fade));
		DrawBox(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(ClaimLeft, Top + ClaimHeight - 1.5f), FVector2f(ClaimWidth, 1.5f), Gold(Pen.Fade));
		DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(ClaimLeft, Middle), 8.f, Gold(Pen.Fade));
		DrawDiamond(Pen.Out, Pen.Layer + 2, Pen.Geometry, FVector2f(ClaimLeft + ClaimWidth, Middle), 8.f, Gold(Pen.Fade));
		Put(Pen, GoalText::Claim, Heading(24.f, 20), ClaimLeft + ClaimWidth * 0.5f, Middle, EAlign::Center, Cream());
	}

	void DrawRow(const FPen& Pen, const FGoalStatus& Row, const FSlateBrush& Starlight, bool bMarked)
	{
		const bool bReady = Row.State == EGoalState::Ready;
		const bool bClaimed = Row.State == EGoalState::Claimed;
		const float Strong = bClaimed ? 0.5f : 1.f;
		constexpr float Middle = RowHeight * 0.5f;
		GoalDrawing::DrawPanel(FPen{ Pen.Out, Pen.Layer, Pen.Geometry, Pen.W, Pen.H, Pen.Fade * (bClaimed ? 0.7f : 1.f) }, FVector2f(Width, RowHeight), bReady ? 0.75f : bMarked ? 0.35f : 0.f);
		const FPen Over{ Pen.Out, Pen.Layer + 3, Pen.Geometry, Pen.W, Pen.H, Pen.Fade };
		if (bMarked) { DrawDiamond(Over.Out, Over.Layer, Over.Geometry, FVector2f(0.f, Middle), 9.f, Gold(Over.Fade)); }
		GoalDrawing::DrawBadge(Over, bClaimed ? FName(TEXT("Check")) : GoalText::GetIcon(*Row.Goal), FVector2f(82.f, Middle), 48.f, Gold(Strong), bReady);

		Put(Over, GoalText::GetName(*Row.Goal), Heading(27.f, 10), TextLeft, 46.f, EAlign::Left, bReady ? Gold() : Cream(Strong));
		GoalDrawing::DrawProgress(Over, FVector2f(TextLeft, 88.f), FVector2f(BarWidth, 12.f), bClaimed ? 1.f : Row.GetProgress(), Gold(Strong));

		if (bReady) { DrawClaim(Over, Middle); }
		else if (bClaimed) { Put(Over, GoalText::Claimed, Body(18.f, EWeight::Medium), CountRight, Middle, EAlign::Right, Cream(0.6f)); }
		else
		{
			Put(Over, GoalText::GetCount(*Row.Goal, Row.Value), Body(19.5f, EWeight::Medium), CountRight, Middle, EAlign::Right, Cream());
			const FVector2f Pin(PinX, Middle);
			if (Row.bPinned) { DrawDiamond(Over.Out, Over.Layer + 1, Over.Geometry, Pin, PinReach, Gold(0.3f * Over.Fade)); }
			DrawDiamondLine(Over.Out, Over.Layer + 2, Over.Geometry, Pin, PinReach, Gold((Row.bPinned ? 1.f : bMarked ? 0.6f : 0.25f) * Over.Fade), 1.5f);
			GoalDrawing::DrawSign(Over, TEXT("Pin"), Pin, 13.f, Gold((Row.bPinned ? 1.f : bMarked ? 0.8f : 0.4f) * Over.Fade), 2.2f);
		}
		GoalDrawing::DrawReward(Over, Starlight, Row.Goal->Starlight, RewardLeft, Middle, 54.f, Strong);
	}
}

using namespace GoalSidePriv;

void SGoalSide::Construct(const FArguments& Args)
{
	OnRead = Args._OnRead;
	OnMark = Args._OnMark;
	OnClaim = Args._OnClaim;
	OnPin = Args._OnPin;
	Starlight = GoalDrawing::MakeStarlight();
}

int32 SGoalSide::GetFirst(int32 Now, int32 Marked, int32 NumRows)
{
	const int32 Shown = FMath::Clamp(Now, Marked - NumVisible + 1, Marked);
	return FMath::Clamp(Shown, 0, FMath::Max(0, NumRows - NumVisible));
}

SGoalSide::EPart SGoalSide::FindPart(const FGoalSideVisning& View, const FVector2f& Place, int32& OutRow) const
{
	const int32 Line = FMath::FloorToInt32(Place.Y / RowStep);
	const float Inside = Place.Y - Line * RowStep;
	OutRow = First + Line;
	if (Line < 0 || Line >= NumVisible || Inside > RowHeight || Place.X < 0.f || Place.X > Width || !View.Rows.IsValidIndex(OutRow)) { return EPart::None; }
	const EGoalState State = View.Rows[OutRow].State;
	if (State == EGoalState::Ready && Place.X >= ClaimLeft && Place.X <= ClaimLeft + ClaimWidth && FMath::Abs(Inside - RowHeight * 0.5f) <= ClaimHeight * 0.5f) { return EPart::Claim; }
	if (State == EGoalState::Open && FMath::Abs(Place.X - PinX) + FMath::Abs(Inside - RowHeight * 0.5f) <= PinReach * 1.3f) { return EPart::Pin; }
	return EPart::Row;
}

int32 SGoalSide::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const FGoalSideVisning View = OnRead.IsBound() ? OnRead.Execute() : FGoalSideVisning();
	const float Fade = Style.GetColorAndOpacityTint().A;
	First = GetFirst(First, View.Marked, View.Rows.Num());
	const int32 Last = FMath::Min(First + NumVisible, View.Rows.Num());
	for (int32 Index = First; Index < Last; ++Index)
	{
		const FGeometry Place = Geometry.MakeChild(FVector2f(Width, RowHeight), FSlateLayoutTransform(FVector2f(0.f, (Index - First) * RowStep)));
		DrawRow(FPen{ Out, Layer, Place, Width, RowHeight, Fade }, View.Rows[Index], *Starlight, Index == View.Marked);
	}
	if (View.Rows.Num() > NumVisible)
	{
		constexpr float Height = RowStep * NumVisible - (RowStep - RowHeight);
		const float Part = Height / View.Rows.Num();
		DrawBox(Out, Layer, Geometry, FVector2f(Width + 16.f, 0.f), FVector2f(2.f, Height), Gold(0.25f * Fade));
		DrawBox(Out, Layer + 1, Geometry, FVector2f(Width + 15.f, First * Part), FVector2f(4.f, NumVisible * Part), Gold(0.9f * Fade));
	}
	return Layer + 8;
}

FReply SGoalSide::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() == EKeys::LeftMouseButton && OnRead.IsBound())
	{
		const FGoalSideVisning View = OnRead.Execute();
		int32 Row = INDEX_NONE;
		const EPart Part = FindPart(View, FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())), Row);
		if (Part != EPart::None)
		{
			const FName Id(View.Rows[Row].Goal->Id);
			OnMark.ExecuteIfBound(Row);
			if (Part == EPart::Claim) { OnClaim.ExecuteIfBound(Id); }
			if (Part == EPart::Pin) { OnPin.ExecuteIfBound(Id); }
		}
	}
	// SMenyRot tar resten, saa menyen beholder tastaturet.
	return FReply::Unhandled();
}

FReply SGoalSide::OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!OnRead.IsBound()) { return FReply::Unhandled(); }
	const FGoalSideVisning View = OnRead.Execute();
	if (View.Rows.Num() == 0) { return FReply::Unhandled(); }
	OnMark.ExecuteIfBound(FMath::Clamp(View.Marked + (Event.GetWheelDelta() > 0.f ? -1 : 1), 0, View.Rows.Num() - 1));
	return FReply::Handled();
}

FCursorReply SGoalSide::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	int32 Row = INDEX_NONE;
	const FGoalSideVisning View = OnRead.IsBound() ? OnRead.Execute() : FGoalSideVisning();
	return FindPart(View, FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())), Row) != EPart::None ? FCursorReply::Cursor(EMouseCursor::Hand) : FCursorReply::Unhandled();
}
