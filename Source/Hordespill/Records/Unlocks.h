#pragma once

#include "CoreMinimal.h"

struct FRecordBook;
struct FStatBook;

/** Noe spilleren fikk for foerste gang. Det viktigste staar foerst. */
enum class EUnlock : uint8 { Boss, Enemy, Card, Pose };

struct FUnlock
{
	EUnlock Type = EUnlock::Card;
	/** Fienden, kortet eller figuren, slik de er lagret. */
	FName Key;
	/** Bare for Pose. */
	int32 Pose = 0;
};

/** Det spilleren hadde da runden sluttet, foer den ble foert inn. */
struct HORDESPILL_API FUnlockBase
{
	TSet<FName> Met;
	TSet<FName> Beaten;
	TSet<FName> Cards;
	TMap<FName, int32> Runs;

	static FUnlockBase Read(const FRecordBook& Records, const FStatBook& Stats);
	/** Alt som er nytt i After. En boss som ble slaatt, staar en gang, ogsaa naar den aldri var moett foer. */
	static TArray<FUnlock> Compare(const FUnlockBase& Before, const FUnlockBase& After);
};
