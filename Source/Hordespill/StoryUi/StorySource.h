#pragma once

#include "CoreMinimal.h"
#include "StoryView.h"

class AHordeGameMode;

/** Alt sidene faar vite av reglene for Story og Endless, samlet her. Ingen andre filer i mappen kjenner reglene. */
namespace StorySource
{
	/** Kapitlet spilleren er kommet til. */
	FStoryChapterView GetChapter(const UObject* World);
	FEndlessView GetEndless(const UObject* World);
	bool IsEndlessOpen(const UObject* World);

	/** Neste runde blir denne runden i kapitlet. */
	void ChooseRound(const UObject* World, int32 Round);
	/** Neste runde blir uten slutt. */
	void ChooseEndless(const UObject* World);

	/** Tom naar runden ikke har noe maal. */
	TOptional<FRunGoalView> GetRunGoal(const AHordeGameMode& GameMode);
	/** Satt naar kapitlet nettopp ble ferdig, til TakeDone er kalt. */
	TOptional<FChapterDoneView> GetDone(const UObject* World);
	void TakeDone(const UObject* World);
}
