#pragma once

#include "CoreMinimal.h"
#include "../Challenges/ChallengeSim.h"
#include "RundeTegning.h"
#include "Widgets/SLeafWidget.h"

class AMenyActor;

/**
 * «Make it harder»: reglene med tillegg og bryter, og summen nederst. Legges inn paa en side, som sender tastene videre:
 * Move for opp og ned, og Toggle for Enter. Musa virker av seg selv. Valget lagres med en gang.
 */
class HORDESPILL_API SRegelPanel : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SRegelPanel) : _Width(800.f), _RowHeight(64.f) {}
		SLATE_ARGUMENT(float, Width)
		SLATE_ARGUMENT(float, RowHeight)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);

	/** false naar markeringen gaar ut av panelet, saa siden kan gaa til neste knapp. Da er ingenting markert. */
	bool Move(int32 Step);
	/** Naar siden kommer inn i panelet, ovenfra eller nedenfra. */
	void Enter(bool bFromBelow);
	void Leave() { Marked = INDEX_NONE; }
	bool IsMarked() const { return Marked != INDEX_NONE; }
	/** Slaar den markerte regelen av eller paa. */
	void Toggle();

	virtual FVector2D ComputeDesiredSize(float) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;

private:
	FChallenges GetChosen() const;
	float GetTop(int32 Index) const;
	int32 Find(const FGeometry& Geometry, const FPointerEvent& Event) const;
	void DrawRow(const RundeTegning::FPen& Pen, int32 Index, const FChallenges& Chosen) const;

	TWeakObjectPtr<AMenyActor> Owner;
	float Width = 0.f;
	float RowHeight = 0.f;
	TSharedPtr<struct FSlateBrush> Star;
	int32 Marked = INDEX_NONE;
};
