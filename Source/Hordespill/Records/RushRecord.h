#pragma once

#include "CoreMinimal.h"
#include "RushRecord.generated.h"

/** En boss som er slaatt i Boss Rush. Boss er navnet fra RecordRules::GetKey. */
struct FRushWin
{
	FName Boss;
	float Seconds = 0.f;
};

/** Rekordene i Boss Rush. Navnene paa feltene er lagret paa disk, saa de kan ikke byttes. */
USTRUCT()
struct HORDESPILL_API FRushRecord
{
	GENERATED_BODY()

	/** Beste runde: kampene til sammen, uten pausene. 0 = ingen. */
	UPROPERTY() float Best = 0.f;
	/** Hvor mange bosser den hadde. Flere bosser er en ny og stoerre proeve, og slaar alltid faerre. */
	UPROPERTY() int32 Bosses = 0;
	UPROPERTY() FName Character;
	/** Beste tid mot hver boss, ogsaa fra runder som ikke ble klart. */
	UPROPERTY() TMap<FName, float> Times;

	/** 0 naar bossen ikke er slaatt i Boss Rush. */
	float GetTime(FName Boss) const { return Times.FindRef(Boss); }
	/** bCleared: alle bossene i runden falt. true naar det ble ny beste runde. */
	bool Add(const TArray<FRushWin>& Wins, bool bCleared, FName Figure);
	/** Det beste av begge. */
	void Merge(const FRushRecord& Other);
	/** Fjerner tall som ikke kan stemme. */
	void Limit();

private:
	bool Improve(float Seconds, int32 Count, FName Figure);
	void Improve(FName Boss, float Seconds);
};
