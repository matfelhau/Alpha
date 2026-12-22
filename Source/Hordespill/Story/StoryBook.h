#pragma once

#include "CoreMinimal.h"
#include "StoryData.h"
#include "StoryBook.generated.h"

/** En runde i historien. Navnene paa feltene er lagret paa disk, saa de kan ikke byttes. */
USTRUCT()
struct FStoryRecord
{
	GENERATED_BODY()

	/** Alle stjernene som er tatt, ogsaa i ulike forsoek. Se StoryStars. */
	UPROPERTY() int32 Stars = 0;
	/** Raskeste tid i sekunder. */
	UPROPERTY() float Best = 0.f;
};

/** Det en klart runde ga. */
struct FStoryFinish
{
	/** Stjernene som er nye. */
	int32 NewStars = 0;
	/** Kapitlet ble ferdig naa, for foerste gang. */
	bool bChapterDone = false;
	/** Belonningen for kapitlet. Skal legges i lommeboken. */
	int32 Starlight = 0;
};

/** Framgangen i historien. Navnene paa feltene er lagret paa disk, saa de kan ikke byttes. */
USTRUCT()
struct HORDESPILL_API FStoryBook
{
	GENERATED_BODY()

	/** Etter id-en til runden. */
	UPROPERTY() TMap<FName, FStoryRecord> Runs;
	/** Kapitlene som har gitt Starlight. */
	UPROPERTY() TArray<FName> Rewarded;

	int32 GetStars(int32 Chapter, int32 Run) const;
	/** 0 naar runden ikke er klart. */
	float GetBest(int32 Chapter, int32 Run) const;
	bool IsCleared(int32 Chapter, int32 Run) const { return (GetStars(Chapter, Run) & StoryStars::Cleared) != 0; }
	/** Hver runde aapnes av den foer, og hvert kapittel av det foer. */
	bool IsOpen(int32 Chapter, int32 Run) const;
	bool IsChapterDone(int32 Chapter) const;
	/** Den foerste runden som ikke er klart, eller INDEX_NONE naar kapitlet er ferdig. */
	int32 GetNextRun(int32 Chapter) const;
	/** Kapitlet spilleren er i. Det siste naar alle er ferdige. */
	int32 GetCurrentChapter() const;
	int32 CountStars(int32 Chapter) const;
	/** Etter kapittel 1, eller med en gang for dem som har spilt foer. */
	bool IsEndlessOpen(bool bHasRecords) const { return bHasRecords || IsChapterDone(0); }

	/** Foerer inn en runde. Uten StoryStars::Cleared endres ingenting. */
	FStoryFinish Finish(int32 Chapter, int32 Run, int32 Stars, float Seconds);
	/** Tar med alt fra en annen bok. Svarer hvor mye Starlight som er gitt i begge to. */
	int32 Merge(const FStoryBook& Other);
	/** Oedelagte tall fra disk skal ikke gi noe som ikke finnes. */
	void Limit();
};
