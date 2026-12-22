#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HomeTeam.generated.h"

class UIldriFigure;
struct FStreamableHandle;

/** The Whole Team: de andre figurene bak den som spilles, i hovedmenyen. Modellene leses i bakgrunnen, og en figur bygges om gangen. */
UCLASS()
class HORDESPILL_API AHomeTeam : public AActor
{
	GENERATED_BODY()

public:
	AHomeTeam();

	/** Kalles hver rute. Selected er plassen i MenyFigurer::All(). bCalled: runden starter, og alle ser paa den som skal inn. */
	void UpdateTeam(int32 Selected, bool bShown, bool bCalled, float DeltaSeconds);
	/** Skjulte figurer staar helt stille, saa runden ikke betaler for dem. */
	void SetShown(bool bShow);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** Bygger den neste som er lest inn. */
	void BuildNext();

	/** Like lang som MenyFigurer::All(). Null for dem uten modell, og til de er bygget. */
	UPROPERTY() TArray<TObjectPtr<UIldriFigure>> Figures;
	TArray<TSharedPtr<FStreamableHandle>> Loading;
	TArray<bool> CanStand;
	TArray<int32> Spots;
	int32 LastSelected = INDEX_NONE;
	/** Saa lenge ser de paa den som nettopp ble valgt. */
	float LookTime = 0.f;
	float Look = 0.f;
	/** Det som sist ble satt. Uten verdi naar det er kommet nye deler. */
	TOptional<bool> Shown;
};
