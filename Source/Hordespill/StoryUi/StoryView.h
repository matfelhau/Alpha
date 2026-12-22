#pragma once

#include "CoreMinimal.h"
#include "../Story/StoryData.h"

struct FGoalFacts;
struct FStoryBook;
struct FStoryRun;
class FStorySim;

/** Det sidene for Story og Endless viser. Fylles i StorySource, og tegnes i StoryDrawing. */

struct FStoryRoundView
{
	FString Name;
	/** Maalet paa en linje. */
	FString Goal;
	/** Tegnet fra GoalDrawing::DrawSign. */
	FName Icon;
	/** Se StoryStars. */
	int32 Stars = 0;
	/** Det den tredje stjernen krever. */
	FString ThirdStar;
	bool bOpen = false;
	int32 Minutes = 0;

	bool IsCleared() const { return (Stars & StoryStars::Cleared) != 0; }
};

struct FStoryChapterView
{
	int32 Number = 1;
	FString Title;
	/** Linjene under navnet. */
	TArray<FString> About;
	TArray<FStoryRoundView> Rounds;
	/** Figuren som blir med naar kapitlet er ferdig. Tom naar ingen gjoer det. */
	FName RewardId;
	FString RewardName;
	FString RewardElement;
	FLinearColor RewardTint = FLinearColor::White;

	/** Uten navnet, elementet og fargen til figuren. De kommer fra figurlisten. */
	static FStoryChapterView Make(const FStoryBook& Book, int32 Chapter);
	int32 CountCleared() const;
	float GetProgress() const { return Rounds.Num() > 0 ? static_cast<float>(CountCleared()) / Rounds.Num() : 0.f; }
	bool IsComplete() const { return Rounds.Num() > 0 && CountCleared() == Rounds.Num(); }
	/** Runden som skal staa markert: den foerste som er aapen og ikke klart, ellers den foerste. */
	int32 GetNext() const;
	/** Naermeste aapne runde den veien, eller den samme. */
	int32 Move(int32 From, int32 Step) const;
};

/** Et merke paa linjen for beste tid i Endless. */
struct FEndlessMark
{
	int32 Seconds = 0;
	int32 Starlight = 0;
	bool bReached = false;
};

struct FEndlessView
{
	float Best = 0.f;
	TArray<FEndlessMark> Marks;
	/** Reglene for en vanskeligere runde vises paa siden, saa resten staar tettere. */
	bool bRules = false;
	/** Usant mens en av reglene er markert. */
	bool bStartMarked = true;

	/** Maalene for lengste runde i Milestones, saa en beloenning aldri finnes to steder. */
	static FEndlessView Make(const FGoalFacts& Facts);
	/** nullptr naar alle er naadd. */
	const FEndlessMark* GetNext() const;
	/** Hvor langt linjen er fylt, 0..1. Merkene staar like langt fra hverandre. */
	float GetFill() const;
	/** Aapnes etter kapittel 1, men er aapen med en gang for den som har spilt foer. */
	static bool IsOpen(bool bFirstChapterDone, int32 Runs) { return bFirstChapterDone || Runs > 0; }
};

/** Resultatet av en runde i historien som er klart. Figuren og det som aapnes, vises bare naar kapitlet ble ferdig. */
struct FStoryDoneView
{
	int32 Number = 1;
	/** Linjen over: kapitlet, eller runden. */
	FString Label;
	FString Title;
	/** Stjernene fra denne runden, se StoryStars. */
	int32 Stars = 0;
	FString ThirdStar;
	int32 Starlight = 0;
	/** Navnet paa det som aapnes, f.eks. Endless. Tomt naar ingenting gjoer det. */
	FString Unlocked;
	FName RewardId;
	FString RewardName;
	FLinearColor RewardTint = FLinearColor::White;
	/** Spilleren hadde henne fra foer. */
	bool bAlreadyOwned = false;

	/** Starlight for runden og kapitlet til sammen. Uten figuren. */
	static FStoryDoneView Make(int32 Chapter, int32 Run, int32 RunStars, bool bChapterDone, int32 Earned);
};

/** Maalet mens runden er i gang. */
struct FRunGoalView
{
	FString Name;
	FString Goal;
	int32 Done = 0;
	/** 0 naar maalet ikke telles, og da vises bare linjen. */
	int32 Total = 0;
	/** Sekunder igjen, eller negativ naar maalet ikke har noen frist. */
	float Left = -1.f;

	/** Simuleringen maa ha en runde. */
	static FRunGoalView Make(const FStorySim& Sim);
};
