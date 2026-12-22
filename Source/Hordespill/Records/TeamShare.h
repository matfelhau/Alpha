#pragma once

#include "CoreMinimal.h"
#include "TeamShare.generated.h"

/** Det en av de tre paa laget gjorde i runden. Spilleren staar foerst. Navnene paa feltene er lagret paa disk, saa de kan ikke byttes. */
USTRUCT()
struct FRunMate
{
	GENERATED_BODY()

	UPROPERTY() FName Character;
	UPROPERTY() FName Element;
	UPROPERTY() double Damage = 0.0;
	/** Liv spilleren fikk tilbake. */
	UPROPERTY() double Healed = 0.0;
	/** Fiender som ble til blomster. */
	UPROPERTY() int32 Flowers = 0;
};

namespace TeamShare
{
	/** Blomstene telles samlet, saa de staar bare hos en som er alene om Bloom. bSecond: spilleren hadde Bloom som element nummer to. */
	HORDESPILL_API void GiveFlowers(TArray<FRunMate>& Team, int32 Flowers, bool bSecond);
	/** Plassen til den som gjorde mest skade. INDEX_NONE naar ingen gjorde noe. */
	HORDESPILL_API int32 GetCrown(const TArray<FRunMate>& Team);
	/** Hele prosent av skaden, som blir 100 til sammen. Bare nuller naar ingen gjorde noe. */
	HORDESPILL_API TArray<int32> GetPercents(const TArray<FRunMate>& Team);
}
