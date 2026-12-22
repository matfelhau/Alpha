#pragma once

#include "CoreMinimal.h"
#include "RundeLag.h"
#include "Widgets/SLeafWidget.h"

struct FRundeVisning;

/** Skjermen under runden: liv, nivaa, EXP og evner nederst, powerups, tid og drap oeverst. Tegner bare det FRundeVisning sier. Nye deler meldes inn i RundeLag.h. */
class SRundeHud : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SRundeHud) {}
		SLATE_ARGUMENT(FRundeLagListe, Layers)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, const TSharedRef<const FRundeVisning>& InView);

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.0, 1080.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;

private:
	TSharedPtr<const FRundeVisning> View;
	FRundeLagListe Layers;
};
