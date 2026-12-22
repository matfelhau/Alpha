#pragma once

#include "CoreMinimal.h"
#include "../Records/Unlocks.h"
#include "RundeShow.h"
#include "Widgets/SCompoundWidget.h"

class AMenyActor;
struct FSlateBrush;
namespace RundeTegning { struct FPen; }

/** Ny rekord og Starlight, foer tallene paa resultatet. Vises en gang per runde, og ett trykk gaar rett til tallene. */
class SRundeShow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SRundeShow) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);
	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override;
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

	/** Dekker resultatet akkurat naa. */
	static bool IsCovering();
	static TSharedPtr<SRundeShow> GetShown();
	/** Eksempeltall til bilder. Bare denne delen vises. */
	void ShowSample(ERundeScene Scene);

private:
	/** Figuren tar posituren sin saa lenge resultatet er oppe. */
	void Strike() const;
	void Draw(const RundeTegning::FPen& Pen) const;
	void DrawRecord(const RundeTegning::FPen& Pen) const;
	void DrawCount(const RundeTegning::FPen& Pen) const;
	void DrawUnlocked(const RundeTegning::FPen& Pen) const;

	TWeakObjectPtr<AMenyActor> Owner;
	FRundeShow Show;
	float Seconds = 0.f;
	float Before = 0.f;
	TArray<FUnlock> Unlocked;
	TSharedPtr<FSlateBrush> Star;
};
