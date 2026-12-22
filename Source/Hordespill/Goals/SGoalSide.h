#pragma once

#include "CoreMinimal.h"
#include "GoalSim.h"
#include "Widgets/SLeafWidget.h"

struct FSlateBrush;

/** Det Milestones viser. */
struct FGoalSideVisning
{
	/** Fra GoalRules::GetMilestones. */
	TArray<FGoalStatus> Rows;
	int32 Marked = 0;
};

/** Milestones: et maal per rad, med framgang, beloenning og en naal som fester maalet til runden. Leser tallene hver gang den tegnes. */
class SGoalSide : public SLeafWidget
{
public:
	DECLARE_DELEGATE_RetVal(FGoalSideVisning, FRead);
	DECLARE_DELEGATE_OneParam(FMark, int32);
	DECLARE_DELEGATE_OneParam(FPick, FName);

	SLATE_BEGIN_ARGS(SGoalSide) {}
		SLATE_EVENT(FRead, OnRead)
		SLATE_EVENT(FMark, OnMark)
		/** Hent beloenningen. */
		SLATE_EVENT(FPick, OnClaim)
		/** Fest eller loesne maalet. */
		SLATE_EVENT(FPick, OnPin)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args);

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1660.0, 724.0); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;

	static constexpr int32 NumVisible = 5;
	/** Den oeverste raden som skal vises. Listen flytter seg bare naar den markerte ellers ville vaert utenfor. */
	static int32 GetFirst(int32 Now, int32 Marked, int32 NumRows);

private:
	enum class EPart : uint8 { None, Row, Claim, Pin };
	EPart FindPart(const FGoalSideVisning& View, const FVector2f& Place, int32& OutRow) const;

	FRead OnRead;
	FMark OnMark;
	FPick OnClaim;
	FPick OnPin;
	TSharedPtr<FSlateBrush> Starlight;
	/** Oeverste rad sist listen ble tegnet. */
	mutable int32 First = 0;
};
