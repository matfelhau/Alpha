#pragma once

#include "CoreMinimal.h"
#include "GoalSim.h"
#include "RunQuest.h"

/** Teksten til maalene, paa engelsk. Egen fil ved siden av GameText.h, saa den kan endres uten aa roere de andre skjermene. */
namespace GoalText
{
	inline const TCHAR* const Milestones = TEXT("Milestones");
	inline const TCHAR* const AlmostThere = TEXT("Almost there");
	inline const TCHAR* const Claim = TEXT("Claim");
	inline const TCHAR* const Claimed = TEXT("Claimed");
	inline const TCHAR* const Pin = TEXT("Pin");
	inline const TCHAR* const Pinned = TEXT("Pinned");
	inline const TCHAR* const KeyPin = TEXT("P");
	inline const TCHAR* const GoalReached = TEXT("Goal reached");
	inline const TCHAR* const ClaimInMenu = TEXT("Claim it in Milestones");

	inline const TCHAR* const Quests = TEXT("Quests");
	inline const TCHAR* const Done = TEXT("Done");

	/** Reach level 12 */
	HORDESPILL_API FString GetName(const FRunQuest& Quest);
	HORDESPILL_API FString GetCount(const FRunQuest& Quest, int32 Value);
	HORDESPILL_API FName GetIcon(const FRunQuest& Quest);
	/** For Juniper Vale */
	HORDESPILL_API FString GetSender(const FString& Name);

	/** Defeat 10,000 enemies */
	HORDESPILL_API FString GetName(const FGoal& Goal);
	/** 14:08 / 15:00. Aldri mer enn maalet. */
	HORDESPILL_API FString GetCount(const FGoal& Goal, int32 Value);
	/** Tegnet, slik GoalDrawing::DrawSign kjenner det. */
	HORDESPILL_API FName GetIcon(const FGoal& Goal);
}
