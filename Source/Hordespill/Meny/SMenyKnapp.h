#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** Menyvalg: lys tekst som faar en gyllen stripe og en ruter naar den er markert. */
class SMenyKnapp : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMenyKnapp) : _Usable(true), _Marked(false), _Centered(false), _Size(26.f) {}
		SLATE_ATTRIBUTE(FText, Text)
		/** Liten tekst til hoeyre. */
		SLATE_ATTRIBUTE(FText, Note)
		SLATE_ATTRIBUTE(bool, Usable)
		SLATE_ATTRIBUTE(bool, Marked)
		/** Fylt knapp med midtstilt tekst i stedet for et valg i en liste. */
		SLATE_ARGUMENT(bool, Centered)
		SLATE_ARGUMENT(float, Size)
		SLATE_EVENT(FSimpleDelegate, OnMark)
		SLATE_EVENT(FSimpleDelegate, OnPress)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);
	/** Hvor teksten slutter, fra venstre kant. Bare for valg i en liste. */
	float GetTextEnd() const;

	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;

private:
	bool IsLit() const { return Usable.Get() && (Marked.Get() || (bCentered && IsHovered())); }
	FSlateColor GetTextColor() const;

	TAttribute<bool> Usable;
	TAttribute<bool> Marked;
	FSimpleDelegate OnMark;
	FSimpleDelegate OnPress;
	bool bCentered = false;
	TSharedPtr<class STextBlock> Name;
	bool bDown = false;
	/** 0..1, glir mot 1 naar valget er markert. */
	float Glow = 0.f;
};
