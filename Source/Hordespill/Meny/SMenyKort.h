#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

struct FMenyKort;

/** Ett av kortene i oppgraderingsvalget. Loeftes og faar gullkant naar det er markert. */
class SMenyKort : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMenyKort) : _Marked(false), _Number(1) {}
		SLATE_ATTRIBUTE(bool, Marked)
		/** Tasten som velger kortet. 0 = kortet bare vises. */
		SLATE_ARGUMENT(int32, Number)
		SLATE_EVENT(FSimpleDelegate, OnMark)
		SLATE_EVENT(FSimpleDelegate, OnPress)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, const FMenyKort& Card);

	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override { return FCursorReply::Cursor(EMouseCursor::Hand); }

private:
	TAttribute<bool> Marked;
	FSimpleDelegate OnMark;
	FSimpleDelegate OnPress;
	bool bDown = false;
	int32 Stars = 0;
	/** 0..1, glir mot 1 naar kortet er markert. */
	float Glow = 0.f;
};
