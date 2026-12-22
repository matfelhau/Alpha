#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class AFigurRekke;
class AMenyActor;

/** Fanen Stats paa Characters: tallene til en figur, og knappen til Compare. */
class SStatFane : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SStatFane) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner, int32 Figure);
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	void OpenCompare();

	TWeakObjectPtr<AMenyActor> Owner;
};

/** Siden Compare: tre figurer ved siden av hverandre. Den markerte er figuren Characters viser naar man gaar tilbake. */
class SCompareSide : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SCompareSide) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);
	virtual ~SCompareSide() override;
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	void Mark(int32 Figure);
	void SyncModels();

	TWeakObjectPtr<AMenyActor> Owner;
	TWeakObjectPtr<AFigurRekke> Models;
};
