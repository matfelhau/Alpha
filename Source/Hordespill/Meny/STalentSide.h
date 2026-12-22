#pragma once

#include "CoreMinimal.h"
#include "TalentVisning.h"
#include "Widgets/SLeafWidget.h"

/** Talents-fanen: tre talents, veien fra nivaa 1 til 5 for det markerte, og knappen som oppgraderer. Leser tallene hver gang den tegnes. */
class STalentSide : public SLeafWidget
{
public:
	DECLARE_DELEGATE_RetVal(FTalentVisning, FRead);
	DECLARE_DELEGATE_OneParam(FMark, int32);

	SLATE_BEGIN_ARGS(STalentSide) {}
		/** Elementet til figuren, som tegn og farge. */
		SLATE_ARGUMENT(FString, Element)
		SLATE_ARGUMENT(FLinearColor, Tint)
		SLATE_EVENT(FRead, OnRead)
		SLATE_EVENT(FMark, OnMark)
		SLATE_EVENT(FSimpleDelegate, OnUpgrade)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(560.0, 590.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;

private:
	/** Raden under musa, eller INDEX_NONE. */
	static int32 FindRow(const FTalentVisning& View, const FVector2f& Place);
	static bool IsOverButton(const FTalentVisning& View, const FVector2f& Place);

	FString Element;
	FLinearColor Tint = FLinearColor::White;
	FRead OnRead;
	FMark OnMark;
	FSimpleDelegate OnUpgrade;
};
