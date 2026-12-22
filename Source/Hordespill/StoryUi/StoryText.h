#pragma once

#include "CoreMinimal.h"

/** Tekstene paa sidene for Story og Endless. Navnene og replikkene i selve historien hoerer til reglene. */
namespace StoryText
{
	inline const TCHAR* const Story = TEXT("Story");
	inline const TCHAR* const Endless = TEXT("Endless");
	inline const TCHAR* const EndlessLine = TEXT("No end. How long can you last?");
	inline const TCHAR* const Training = TEXT("Training Ground");
	inline const TCHAR* const TrainingLine = TEXT("Try characters and abilities");
	inline const TCHAR* const FinishFirst = TEXT("Finish Chapter 1");
	inline const TCHAR* const NoBest = TEXT("No runs yet");
	inline const TCHAR* const YourBest = TEXT("Your best");
	inline const TCHAR* const AllReached = TEXT("You have reached them all");
	inline const TCHAR* const Start = TEXT("Start");
	inline const TCHAR* const PlayAgain = TEXT("Play again");
	inline const TCHAR* const FinishTheChapter = TEXT("Finish the chapter");
	inline const TCHAR* const StayHere = TEXT("Stay here");
	inline const TCHAR* const Continue = TEXT("Continue");
	inline const TCHAR* const Home = TEXT("Home");

	/** Kartet. Et kapittel som ikke finnes ennaa, sier ingenting om handlingen. */
	inline const TCHAR* const NotKnown = TEXT("???");
	inline const TCHAR* const ComesLater = TEXT("Coming soon");
	inline const TCHAR* const ChapterCleared = TEXT("Chapter complete");
	inline const TCHAR* const OpenChapter = TEXT("Open chapter");
	inline FString FinishChapter(int32 Number) { return FString::Printf(TEXT("Finish Chapter %d first"), Number); }
	inline FString NextRound(const FString& Name) { return TEXT("Next: ") + Name; }

	/** 14:26 */
	inline FString Clock(float Seconds)
	{
		const int32 Whole = FMath::Max(0, FMath::FloorToInt32(Seconds));
		return FString::Printf(TEXT("%d:%02d"), Whole / 60, Whole % 60);
	}
	inline FString Best(float Seconds) { return TEXT("Best ") + Clock(Seconds); }
	inline FString Chapter(int32 Number) { return FString::Printf(TEXT("Chapter %d"), Number); }
	/** Til aapningen, der tallet skrives med bokstaver. */
	inline FString ChapterInWords(int32 Number)
	{
		const TCHAR* const Words[] = { TEXT("One"), TEXT("Two"), TEXT("Three"), TEXT("Four"), TEXT("Five") };
		return Number >= 1 && Number <= static_cast<int32>(UE_ARRAY_COUNT(Words)) ? FString(TEXT("Chapter ")) + Words[Number - 1] : Chapter(Number);
	}
	inline FString ChapterTitle(int32 Number, const FString& Title) { return Chapter(Number) + TEXT(" \u00b7 ") + Title; }
	inline FString ChapterDone(int32 Number) { return Chapter(Number) + TEXT(" complete"); }
	inline FString About(int32 Minutes) { return FString::Printf(TEXT("About %d %s"), Minutes, Minutes == 1 ? TEXT("minute") : TEXT("minutes")); }
	inline FString Joins(const FString& Name) { return Name + TEXT(" joins"); }
	inline FString Joined(const FString& Name) { return Name + TEXT(" joined you"); }
	inline FString AlreadyWithYou(const FString& Name) { return Name + TEXT(" is already with you"); }
	inline FString YoursToKeep(const FString& Element) { return Element + TEXT(". Yours to keep."); }
	inline FString NextReward(int32 Seconds) { return TEXT("Next reward \u00b7 ") + Clock(static_cast<float>(Seconds)); }
	inline FString Starlight(int32 Count) { return FString::FormatAsNumber(Count) + TEXT(" Starlight"); }
	inline FString NewMode(const FString& Name) { return TEXT("New mode: ") + Name; }
	/** Den tredje stjernen. */
	inline FString Under(float Seconds) { return FMath::Fmod(Seconds, 60.f) == 0.f ? FString::Printf(TEXT("Under %d minutes"), FMath::RoundToInt32(Seconds / 60.f)) : TEXT("Under ") + Clock(Seconds); }
	inline FString Defeat(int32 Count) { return FString::Printf(TEXT("%d enemies defeated"), Count); }
	inline FString DoneOf(int32 Done, int32 Total) { return FString::Printf(TEXT("%d of %d"), Done, Total); }
	inline FString Left(float Seconds) { return Clock(FMath::CeilToFloat(Seconds)) + TEXT(" left"); }
	inline const TCHAR* const Cleared = TEXT("Cleared");
	inline const TCHAR* const NoOneFell = TEXT("No one fell");

	inline const TCHAR* const BossRush = TEXT("Boss Rush");
	inline const TCHAR* const BossRushLine = TEXT("Every boss you have met, one after another. Your health does not come back.");
	/** Til kapittel 2 finnes. Se UHordeProgress::IsRushOpen. */
	inline const TCHAR* const RushLocked = TEXT("Defeat every boss once");
	inline const TCHAR* const BestRun = TEXT("Best run");
	inline const TCHAR* const NewBoss = TEXT("New");
	inline const TCHAR* const NewBest = TEXT("New best");
	inline const TCHAR* const NewBestRun = TEXT("New best run");
	inline const TCHAR* const NotDefeated = TEXT("Not defeated");
	inline const TCHAR* const NotReached = TEXT("Not reached");
	inline const TCHAR* const EveryBoss = TEXT("Every boss defeated");
	inline const TCHAR* const DefeatThemAll = TEXT("Defeat them all to set a best run");
	inline FString BossesDefeated(int32 Count, int32 Total) { return FString::Printf(TEXT("%d of %d defeated"), Count, Total); }
}
