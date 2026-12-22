#pragma once

#include "CoreMinimal.h"

/**
 * Teksten paa sidene rundt figurene, paa engelsk. Ligger for seg selv og ikke i GameText.h,
 * saa flere kan skrive sider samtidig. Historiene staar i FigurHistorie.cpp.
 */
namespace SideTekst
{
	inline const TCHAR* const Prepare = TEXT("Prepare");
	inline const TCHAR* const ThisRun = TEXT("This run");
	inline const TCHAR* const BestTime = TEXT("Best time");
	inline const TCHAR* const NoRecord = TEXT("Not set");
	inline const TCHAR* const Boon = TEXT("Boon");
	inline const TCHAR* const NoBoon = TEXT("No boon");
	inline const TCHAR* const BoonPower = TEXT("Boon of Power");
	inline const TCHAR* const BoonVitality = TEXT("Boon of Vitality");
	inline FString StartWith(const FString& Card) { return FString::Printf(TEXT("Start with %s level 1"), *Card); }
	inline FString Owned(int32 Count) { return FString::Printf(TEXT("x%d"), Count); }
	inline const TCHAR* const NoneLeft = TEXT("You have none. Find them in the Shop.");
	inline const TCHAR* const HelpsWith = TEXT("Helps with");
	inline const TCHAR* const EmptySlot = TEXT("No helper");
	inline const TCHAR* const Add = TEXT("Add");
	inline const TCHAR* const Remove = TEXT("Remove");
	inline const TCHAR* const Swap = TEXT("Swap");
	inline const TCHAR* const Start = TEXT("Start");
	inline const TCHAR* const Character = TEXT("Character");
	inline const TCHAR* const Helpers = TEXT("Helpers");

	inline const TCHAR* const RowPoses = TEXT("Pose");
	inline const TCHAR* const RowFilm = TEXT("Watch");
	inline const TCHAR* const RowStory = TEXT("Story");
	inline const TCHAR* const RowBond = TEXT("Bond");

	inline const TCHAR* const Collection = TEXT("Collection");
	inline FString Count(int32 Have, int32 All) { return FString::Printf(TEXT("%d / %d"), Have, All); }
	inline const TCHAR* const Open = TEXT("Open");

	inline const TCHAR* const Weapons = TEXT("Weapons");
	inline FString MadeFor(const FString& Name) { return FString::Printf(TEXT("Made for %s"), *Name); }
	inline FString FitsAny(const FString& Kind) { return FString::Printf(TEXT("%s for anyone who can use it"), *Kind); }
	inline const TCHAR* const NotOwned = TEXT("Not in your collection yet");
	inline const TCHAR* const Equip = TEXT("Equip");
	inline FString InUseBy(const FString& Name) { return FString::Printf(TEXT("%s uses this"), *Name); }

	inline const TCHAR* const Likes = TEXT("Likes");
	inline const TCHAR* const Dislikes = TEXT("Dislikes");
	inline FString Chapter(int32 Number) { return FString::Printf(TEXT("Chapter %d"), Number); }
	inline FString RunsLeft(int32 Runs, const FString& Name) { return FString::Printf(TEXT("Play %d more %s as %s"), Runs, Runs == 1 ? TEXT("run") : TEXT("runs"), *Name); }
	inline const TCHAR* const NoStory = TEXT("This story is still being written.");
	inline const TCHAR* const KeyChapter = TEXT("Chapter");

	inline const TCHAR* const Poses = TEXT("Poses");
	inline const TCHAR* const PoseNames[] = { TEXT("Calm"), TEXT("Ready"), TEXT("Playful") };
	inline FString NeedsBond(int32 Level) { return FString::Printf(TEXT("Unlocks at Bond %d"), Level); }

	inline FString Bond(int32 Level) { return FString::Printf(TEXT("Bond %d"), Level); }
	inline FString StoryReward(int32 Number) { return FString::Printf(TEXT("Story, chapter %d"), Number); }
	inline FString PoseReward(const FString& Name) { return FString::Printf(TEXT("Pose: %s"), *Name); }
	inline const TCHAR* const BondMax = TEXT("You know each other by heart");
	inline const TCHAR* const BondNote = TEXT("Bond never makes attacks stronger.");

	inline const TCHAR* const DragToTurn = TEXT("Drag to turn");
	inline const TCHAR* const Scroll = TEXT("Scroll");
	inline const TCHAR* const Zoom = TEXT("Zoom");
	inline const TCHAR* const DoubleClick = TEXT("Double click");
	inline const TCHAR* const CloseUp = TEXT("Close-up");
	inline const TCHAR* const Turn = TEXT("Turn");

	inline const TCHAR* const InDevelopment = TEXT("In development");
	inline const TCHAR* const Damage = TEXT("Damage");
	inline const TCHAR* const Cooldown = TEXT("Cooldown");
	inline const TCHAR* const Rings = TEXT("Rings");
	inline const TCHAR* const FullChain = TEXT("Full chain");
	inline FString Times(float Value) { return FString::Printf(TEXT("%.3g times damage"), Value); }
	inline const TCHAR* const Every = TEXT("Every");
	inline const TCHAR* const Range = TEXT("Reach");
	inline FString Seconds(float Value) { return FString::Printf(TEXT("%.2g s"), Value); }
	inline FString Meters(float Centimeters) { return FString::Printf(TEXT("%.1f m"), Centimeters / 100.f); }

	inline const TCHAR* const Select = TEXT("Select");
	inline const TCHAR* const Back = TEXT("Back");
	inline const TCHAR* const Element = TEXT("Element");
	inline const TCHAR* const Abilities = TEXT("Abilities");
}
