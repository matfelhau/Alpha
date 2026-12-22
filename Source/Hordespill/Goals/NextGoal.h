#pragma once

#include "CoreMinimal.h"
#include "GoalSim.h"

/** Siden et neste maal aapner. */
enum class EGoalPlace : uint8 { Milestones, Records, FieldGuide, Talents, Awakening, Summon };

/** Noe spilleren er paa vei mot. Kommer fra Milestones, og fra de andre sidene naar de er klare. All tekst paa engelsk. */
struct FNextGoal
{
	/** Maalet paa siden, f.eks. navnet i tabellen med maal. */
	FName Id;
	EGoalPlace Place = EGoalPlace::Milestones;
	FName Icon;
	FString Name;
	/** 8 / 10 runs */
	FString Count;
	/** 0..1. Det som er i maal, vises ikke. */
	float Progress = 0.f;
};

namespace NextGoals
{
	inline constexpr int32 NumShown = 3;

	/** Maalene som gjenstaar i Milestones. */
	HORDESPILL_API TArray<FNextGoal> FromMilestones(TConstArrayView<FGoalStatus> Milestones);
	/** De naermeste foerst. Like langt unna beholder rekkefoelgen. */
	HORDESPILL_API TArray<FNextGoal> Pick(TConstArrayView<FNextGoal> All, int32 Count = NumShown);
}
