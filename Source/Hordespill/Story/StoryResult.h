#pragma once

#include "CoreMinimal.h"
#include "../Summon/SummonSim.h"
#include "StoryBook.h"

/** Hvordan en runde i historien gikk, til resultatet. */
struct FStoryResult
{
	/** INDEX_NONE til runden er over, og etter en vanlig runde. */
	int32 Chapter = INDEX_NONE;
	int32 Run = INDEX_NONE;
	bool bCleared = false;
	/** Hun falt en gang, og reiste seg. */
	bool bFell = false;
	/** Stjernene fra denne runden, se StoryStars. */
	int32 Stars = 0;
	float Seconds = 0.f;
	/** Det som var nytt, og belonningen for kapitlet. Kommer i tillegg til det vanlige for runden, UHordeProgress::GetLastReward. */
	FStoryFinish Finish;
	/** Figuren fra kapitlet, naar hun ble gitt naa. bNew er usant naar spilleren hadde henne fra foer. */
	TOptional<FSummonResult> Gift;
};
