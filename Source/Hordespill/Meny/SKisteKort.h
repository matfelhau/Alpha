#pragma once

#include "CoreMinimal.h"
#include "MenyActor.h"
#include "Widgets/SCompoundWidget.h"

/** Et kort fra kisten. Lavere enn kortene i valget mellom tre, saa kisten faar plass under. */
class SKisteKort : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKisteKort) : _Best(false) {}
		/** Kortet i midten: dobbel ramme og stoerre skrift. */
		SLATE_ARGUMENT(bool, Best)
		SLATE_EVENT(FSimpleDelegate, OnPress)
	SLATE_END_ARGS()

	/** Size er stoerrelsen paa kortet, se KisteBilde::GetCard. */
	void Construct(const FArguments& Args, const FMenyKort& InCard, const FVector2f& Size);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;

private:
	FMenyKort Card;
	FSimpleDelegate OnPress;
	bool bBest = false;
	bool bDown = false;
};
