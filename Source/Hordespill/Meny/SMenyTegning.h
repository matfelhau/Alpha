#pragma once

#include "CoreMinimal.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

/** Flate som tegnes av en funksjon. Brukes til sloer, streker og elementtegn. Fanger aldri musa. */
class SMenyTegning : public SLeafWidget
{
public:
	using FDraw = TFunction<void(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, float Fade)>;

	SLATE_BEGIN_ARGS(SMenyTegning) : _Size(FVector2D::ZeroVector) {}
		SLATE_ARGUMENT(FVector2D, Size)
		SLATE_ARGUMENT(FDraw, Draw)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args)
	{
		Size = Args._Size;
		Draw = Args._Draw;
		SetVisibility(EVisibility::HitTestInvisible);
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return Size; }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override
	{
		if (Draw) { Draw(Out, Layer, Geometry, Style.GetColorAndOpacityTint().A); }
		return Layer + 4;
	}

private:
	FVector2D Size = FVector2D::ZeroVector;
	FDraw Draw;
};
