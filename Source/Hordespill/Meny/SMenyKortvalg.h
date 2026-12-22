#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

struct FMenyKort;
struct FMenyKortvalg;
enum class EKortvalg : uint8;

/** Reroll, Banish og Hold under kortene. Leser tallene hver gang de tegnes. */
class SMenyKortvalg : public SLeafWidget
{
public:
	DECLARE_DELEGATE_RetVal(FMenyKortvalg, FRead);
	/** Kortet som er markert, eller null. */
	DECLARE_DELEGATE_RetVal(const FMenyKort*, FReadCard);
	DECLARE_DELEGATE_OneParam(FPress, EKortvalg);

	SLATE_BEGIN_ARGS(SMenyKortvalg) {}
		SLATE_EVENT(FRead, OnRead)
		SLATE_EVENT(FReadCard, OnReadCard)
		SLATE_EVENT(FPress, OnPress)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);

	virtual FVector2D ComputeDesiredSize(float) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;

private:
	/** Knappen paa dette stedet, eller INDEX_NONE. */
	static int32 FindButton(const FVector2f& Place);

	FRead OnRead;
	FReadCard OnReadCard;
	FPress OnPress;
};
