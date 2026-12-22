#pragma once

#include "CoreMinimal.h"
#include "Figurside.h"
#include "Widgets/SLeafWidget.h"

/** Viser en FFigurside. Siden tegnes paa en flate midt i det den faar, og mus og taster oversettes til sidens maal. */
class SFigurside : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SFigurside) : _Stage(FVector2f(1920.f, 1080.f)) {}
		SLATE_ARGUMENT(FVector2f, Stage)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, const TSharedRef<FFigurside>& InPage);

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Stage); }
	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	/** Kalles av SMenyRot. Uten svar gaar Esc tilbake. */
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void OnMouseLeave(const FPointerEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;

	static TOptional<ESidetast> FindKey(const FKey& Key);

private:
	FVector2f GetPlace(const FGeometry& Geometry, const FPointerEvent& Event) const;
	TOptional<FSidefelt> FindField(const FVector2f& Place) const;

	TSharedPtr<FFigurside> Page;
	FVector2f Stage = FVector2f(1920.f, 1080.f);
	/** Feltet knappen gikk ned paa. Trykket teller naar den slippes over det samme. */
	TOptional<FSidefelt> Down;
	FVector2f LastPlace = FVector2f(0.f, 0.f);
	float Moved = 0.f;
};
