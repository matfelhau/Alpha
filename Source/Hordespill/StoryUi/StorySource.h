#pragma once

#include "CoreMinimal.h"
#include "RushView.h"
#include "StoryMap.h"
#include "StoryView.h"

class AHordeGameMode;

/** Alt sidene henter fra spillet, og valgene de gjoer, samlet her. */
namespace StorySource
{
	/** Kapitlet spilleren er kommet til. */
	FStoryChapterView GetChapter(const UObject* World);
	/** Kapitlet som er valgt paa kartet, ellers det spilleren er kommet til. */
	FStoryChapterView GetChosenChapter(const UObject* World);
	/** Number er FStoryChapterView::Number. 0 gaar tilbake til kapitlet spilleren er kommet til. */
	void ShowChapter(int32 Number);
	FStoryMapView GetMap(const UObject* World);
	FEndlessView GetEndless(const UObject* World);
	bool IsEndlessOpen(const UObject* World);

	/** Neste runde blir denne runden i kapitlet. Number er FStoryChapterView::Number. */
	bool ChooseRound(const UObject* World, int32 Number, int32 Round);
	/** Neste runde blir uten slutt. */
	bool ChooseEndless(const UObject* World);

	FRushView GetRush(const UObject* World);
	bool IsRushOpen(const UObject* World);
	/** Neste runde blir Boss Rush. */
	bool ChooseRush(const UObject* World);
	/** Den siste runden, naar den var Boss Rush, ogsaa naar spilleren falt. */
	TOptional<FRushDoneView> GetRushDone(const UObject* World);

	/** Den siste runden, naar den hoerer til historien og ble klart. */
	TOptional<FStoryDoneView> GetDone(const UObject* World);
}
