#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "MenyStil.h"
#include "Widgets/SLeafWidget.h"

DECLARE_DELEGATE_OneParam(FOnMenySkyver, int32);

/** Volumskyver, 0 til 100 prosent. Dras eller klikkes med musa. */
class SMenySkyver : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SMenySkyver) : _Percent(0) {}
		SLATE_ATTRIBUTE(int32, Percent)
		SLATE_EVENT(FOnMenySkyver, OnChange)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args)
	{
		Percent = Args._Percent;
		OnChange = Args._OnChange;
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(270.0, 40.0); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		using namespace MenyStil;
		const FVector2f Size = Geometry.GetLocalSize();
		const float Fade = Style.GetColorAndOpacityTint().A;
		const float Length = Size.X - 2.f * Edge;
		const float Filled = Length * Percent.Get() / 100.f;
		const float Y = Size.Y * 0.5f;
		DrawBox(Out, Layer, Geometry, FVector2f(Edge, Y - 1.5f), FVector2f(Length, 3.f), Cream(0.25f * Fade));
		DrawBox(Out, Layer + 1, Geometry, FVector2f(Edge, Y - 1.5f), FVector2f(Filled, 3.f), Gold(Fade));
		DrawDiamond(Out, Layer + 2, Geometry, FVector2f(Edge + Filled, Y), 9.f, Gold(Fade));
		return Layer + 3;
	}

	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
		Follow(Geometry, Event);
		return FReply::Handled().CaptureMouse(SharedThis(this));
	}

	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (!HasMouseCapture()) { return FReply::Unhandled(); }
		Follow(Geometry, Event);
		return FReply::Handled();
	}

	virtual FReply OnMouseButtonUp(const FGeometry&, const FPointerEvent& Event) override
	{
		return HasMouseCapture() && Event.GetEffectingButton() == EKeys::LeftMouseButton ? FReply::Handled().ReleaseMouseCapture() : FReply::Unhandled();
	}

	virtual FCursorReply OnCursorQuery(const FGeometry&, const FPointerEvent&) const override { return FCursorReply::Cursor(EMouseCursor::Hand); }

private:
	/** Plass til ruteren i endene. */
	static constexpr float Edge = 10.f;

	void Follow(const FGeometry& Geometry, const FPointerEvent& Event)
	{
		const FVector2f Local = FVector2f(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
		const float Length = FMath::Max(static_cast<float>(Geometry.GetLocalSize().X) - 2.f * Edge, 1.f);
		OnChange.ExecuteIfBound(FMath::Clamp(FMath::RoundToInt32(100.f * (Local.X - Edge) / Length), 0, 100));
	}

	TAttribute<int32> Percent;
	FOnMenySkyver OnChange;
};
