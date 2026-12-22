#pragma once

#include "CoreMinimal.h"
#include "GoalSim.h"
#include "Widgets/SLeafWidget.h"

struct FSlateBrush;

/** Det festede maalet som en quest til hoeyre paa skjermen under runden. Tegner ingenting uten et maal. Fanger aldri musa. */
class SGoalQuest : public SLeafWidget
{
public:
	DECLARE_DELEGATE_RetVal(const FGoalQuest*, FRead);

	SLATE_BEGIN_ARGS(SGoalQuest) {}
		SLATE_EVENT(FRead, OnRead)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);

	/** Legges helt ut til hoeyre kant. */
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(560.0, 150.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;

private:
	FRead OnRead;
	TSharedPtr<FSlateBrush> Starlight;
};
