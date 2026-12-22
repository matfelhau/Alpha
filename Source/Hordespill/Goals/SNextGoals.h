#pragma once

#include "CoreMinimal.h"
#include "NextGoal.h"
#include "Widgets/SLeafWidget.h"

/** «Almost there» i hovedmenyen: de naermeste maalene. Et trykk gaar rett til siden. Tegner ingenting naar det ikke er noen. */
class SNextGoals : public SLeafWidget
{
public:
	DECLARE_DELEGATE_RetVal(TArray<FNextGoal>, FRead);
	DECLARE_DELEGATE_OneParam(FOpen, const FNextGoal&);

	SLATE_BEGIN_ARGS(SNextGoals) {}
		/** Fra NextGoals::Pick. */
		SLATE_EVENT(FRead, OnRead)
		SLATE_EVENT(FOpen, OnOpen)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(440.0, 344.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;

private:
	static int32 FindRow(int32 NumRows, const FVector2f& Place);

	FRead OnRead;
	FOpen OnOpen;
};
