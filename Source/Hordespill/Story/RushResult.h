#pragma once

#include "CoreMinimal.h"
#include "../Records/RushRecord.h"
#include "RushSim.h"

/** Hvordan en Boss Rush gikk, til resultatet. */
struct FRushResult
{
	/** Tom til runden er over, og etter andre runder. Ogsaa bossene som ikke ble slaatt, er med. */
	TArray<FRushTime> Times;
	bool bCleared = false;
	/** Kampene til sammen, uten pausene. */
	float Total = 0.f;
	bool bNewBest = false;
	/** Rekordene foer denne runden, saa resultatet kan vise forskjellen. */
	FRushRecord Before;
};
