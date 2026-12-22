#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** En vare i shoppen, med samme ramme som powerup-kortene. Bare et klikk paa prisen kjoeper. */
class SMenyVare : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMenyVare) : _Marked(false), _Usable(true) {}
		SLATE_ATTRIBUTE(bool, Marked)
		/** Kan kjoepes akkurat naa. */
		SLATE_ATTRIBUTE(bool, Usable)
		/** Tegnet eller bildet oeverst. */
		SLATE_NAMED_SLOT(FArguments, Picture)
		SLATE_ARGUMENT(FString, Name)
		/** Hvor mange, eller hvor lenge den varer. */
		SLATE_ARGUMENT(FString, Amount)
		SLATE_ARGUMENT(FString, Description)
		SLATE_ATTRIBUTE(FText, Status)
		SLATE_NAMED_SLOT(FArguments, Price)
		SLATE_EVENT(FSimpleDelegate, OnMark)
		SLATE_EVENT(FSimpleDelegate, OnPress)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);

	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;

private:
	bool IsOverPrice(const FGeometry& Geometry, const FPointerEvent& Event) const;

	TAttribute<bool> Marked;
	TAttribute<bool> Usable;
	FSimpleDelegate OnMark;
	FSimpleDelegate OnPress;
	bool bDown = false;
	/** 0..1, glir mot 1 naar varen er markert. */
	float Glow = 0.f;
};
