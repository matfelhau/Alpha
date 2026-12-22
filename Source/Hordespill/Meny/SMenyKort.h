#pragma once

#include "CoreMinimal.h"
#include "MenyActor.h"
#include "Widgets/SCompoundWidget.h"


/** Ett av kortene i oppgraderingsvalget. Loeftes og faar gullkant naar det er markert. */
class SMenyKort : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMenyKort) : _Marked(false), _Flipped(false), _Turned(1.f), _Dim(0.f), _Number(1) {}
		SLATE_ATTRIBUTE(bool, Marked)
		/** Viser alle nivaaene paa baksiden. Musa kan ogsaa holdes paa kortet. */
		SLATE_ATTRIBUTE(bool, Flipped)
		/** 0 = ligger med ryggen opp, 1 = snudd. */
		SLATE_ATTRIBUTE(float, Turned)
		/** 0..1, hvor mye kortet er tonet ned. */
		SLATE_ATTRIBUTE(float, Dim)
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
	enum class EFace : uint8 { Front, Levels, Cover };
	EFace GetFace() const;
	/** Synlig bare paa denne siden av kortet. */
	TAttribute<EVisibility> ShownOn(EFace Face) const;
	TSharedRef<SWidget> BuildFront(int32 Number) const;
	TSharedRef<SWidget> BuildLevels() const;
	TSharedRef<SWidget> BuildTag(const FString& Line, FName Icon, const FLinearColor& Tint) const;
	TSharedRef<SWidget> BuildIcon(float Size) const;

	FMenyKort Card;
	TAttribute<bool> Marked;
	TAttribute<bool> Flipped;
	TAttribute<float> Turned;
	TAttribute<float> Dim;
	/** 0..1, glir mot 1 mens nivaaene vises. */
	float Flip = 0.f;
	/** Sekunder musa er holdt nede. */
	float DownTime = 0.f;
	FSimpleDelegate OnMark;
	FSimpleDelegate OnPress;
	bool bDown = false;
	/** 0..1, glir mot 1 naar kortet er markert. */
	float Glow = 0.f;
};
