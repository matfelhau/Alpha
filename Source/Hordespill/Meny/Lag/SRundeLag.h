#pragma once

#include "CoreMinimal.h"
#include "../../HordeRoster.h"
#include "RundeLag.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SLeafWidget.h"

/** Et tegn paa kartet, som boss eller kiste. */
struct FKartmerke
{
	FName Icon;
	FLinearColor Tint = FLinearColor::White;
	FVector2f Place = FVector2f(0.f, 0.f);
};

/** Alt laget viser. Fylles av URundeLagSystem. */
struct FRundeLagVisning
{
	/** Hvor synlig alt bortsett fra nedtellingen er, 0..1. */
	float Shown = 0.f;

	int32 Streak = 0;
	float StreakShown = 0.f;
	float StreakLeft = 0.f;
	float StreakPop = 0.f;

	/** 0 naar det ikke telles ned. */
	int32 Countdown = 0;
	float CountdownLeft = 0.f;

	TArray<FPlukkrad> Rows;

	bool bMap = false;
	FHordeKart Map;
	TArray<FKartmerke> Marks;

	EHordeElement Element = EHordeElement::Fire;
	FString Speaker;
	FString Line;
	float LineShown = 0.f;

	/** Hvit flate til kartet, og bildet av figuren. Uten bilde vises elementet. */
	FSlateBrush White;
	FSlateBrush Portrait;
	bool bPortrait = false;
};

/** Laget oppaa SRundeHud: rekken, nedtellingen, plukklisten, kartet og replikkene. Tegner bare det FRundeLagVisning sier. */
class SRundeLag : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SRundeLag) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, const TSharedRef<const FRundeLagVisning>& InView);

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1920.0, 1080.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;

private:
	TSharedPtr<const FRundeLagVisning> View;
};
