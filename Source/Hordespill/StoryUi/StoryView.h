#pragma once

#include "CoreMinimal.h"

struct FGoalBook;
struct FGoalFacts;

/** Det sidene for Story og Endless viser. Fylles i StorySource, og tegnes i StoryDrawing. */

/** Stjernene for en runde i historien, som bit. */
enum class EStoryStar : uint8 { Cleared = 1, NoFall = 2, Fast = 4 };

struct FStoryRoundView
{
	FString Name;
	/** Maalet paa en linje. */
	FString Goal;
	/** Tegnet fra GoalDrawing::DrawSign. */
	FName Icon;
	/** EStoryStar satt sammen. */
	uint8 Stars = 0;
	bool bOpen = false;
	int32 Minutes = 0;

	bool Has(EStoryStar Star) const { return (Stars & static_cast<uint8>(Star)) != 0; }
	bool IsCleared() const { return Has(EStoryStar::Cleared); }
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

	/** Maalene for lengste runde i Milestones, saa en beloenning aldri finnes to steder. */
	static FEndlessView Make(const FGoalFacts& Facts);
	/** nullptr naar alle er naadd. */
	const FEndlessMark* GetNext() const;
	/** Hvor langt linjen er fylt, 0..1. Merkene staar like langt fra hverandre. */
	float GetFill() const;
	/** Aapnes etter kapittel 1, men er aapen med en gang for den som har spilt foer. */
	static bool IsOpen(bool bFirstChapterDone, int32 Runs) { return bFirstChapterDone || Runs > 0; }
};

/** Resultatet naar kapitlet er ferdig. */
struct FChapterDoneView
{
	int32 Number = 1;
	/** Overskriften, delt i linjer. */
	TArray<FString> Lines;
	uint8 Stars = 0;
	/** Grensen for tidsstjernen. */
	int32 FastMinutes = 0;
	int32 Starlight = 0;
	/** Navnet paa det som aapnes, f.eks. Endless. Tomt naar ingenting gjoer det. */
	FString Unlocked;
	FName RewardId;
	FString RewardName;
	FLinearColor RewardTint = FLinearColor::White;
	/** Spilleren hadde henne fra foer. */
	bool bAlreadyOwned = false;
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
};
