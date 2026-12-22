#pragma once

#include "CoreMinimal.h"
#include "KortVisning.h"
#include "Widgets/SCompoundWidget.h"

class AMenyActor;

/** Siden Cards i hovedmenyen. Leser tallene en gang, naar den aapnes. */
class SKortSamling : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SKortSamling) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

	/** Den siden som er oppe. */
	static TSharedPtr<SKortSamling> GetShown();
	void Mark(int32 Index);

private:
	TWeakObjectPtr<AMenyActor> Owner;
	FKortsamling View;
	int32 Marked = 0;
};
