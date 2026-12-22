#include "GoalText.h"

#include "../GameText.h"
#include "../Meny/RundeVisning.h"

namespace
{
	FString GetPlural(EHordeKind Kind)
	{
		switch (Kind)
		{
		case EHordeKind::Skitter: return GameText::Several(GameText::Skitter);
		case EHordeKind::Thornback: return GameText::Several(GameText::Thornback);
		case EHordeKind::Lancer: return GameText::Several(GameText::Lancer);
		case EHordeKind::Lampwisp: return GameText::Several(GameText::Lampwisp);
		default: return GameText::Several(GameText::Gloamling);
		}
	}
}

FString GoalText::GetName(const FGoal& Goal)
{
	const FString Number = RundeTekst::Grouped(Goal.Target);
	switch (Goal.Measure)
	{
	case EGoalMeasure::Kills: return FString::Printf(TEXT("Defeat %s enemies"), *Number);
	case EGoalMeasure::LongestRun: return FString::Printf(TEXT("Survive %d minutes"), Goal.Target / 60);
	case EGoalMeasure::Runs: return FString::Printf(TEXT("Play %s runs"), *Number);
	case EGoalMeasure::Bosses: return FString::Printf(TEXT("Beat %s bosses"), *Number);
	case EGoalMeasure::BossKindsInRun: return TEXT("Beat both bosses in one run");
	case EGoalMeasure::KindKills: return FString::Printf(TEXT("Defeat %s %s"), *Number, *GetPlural(Goal.Kind));
	case EGoalMeasure::KindInRun: return FString::Printf(TEXT("Defeat %s %s in one run"), *Number, *GetPlural(Goal.Kind));
	case EGoalMeasure::Flowers: return FString::Printf(TEXT("Turn %s enemies into flowers"), *Number);
	}
	return FString();
}

FString GoalText::GetCount(const FGoal& Goal, int32 Value)
{
	const int32 Shown = FMath::Clamp(Value, 0, Goal.Target);
	const bool bTime = Goal.Measure == EGoalMeasure::LongestRun;
	const FString Now = bTime ? RundeTekst::Countdown(Shown) : RundeTekst::Grouped(Shown);
	const FString Target = bTime ? RundeTekst::Countdown(Goal.Target) : RundeTekst::Grouped(Goal.Target);
	return FString::Printf(TEXT("%s / %s"), *Now, *Target);
}

FName GoalText::GetIcon(const FGoal& Goal)
{
	switch (Goal.Measure)
	{
	case EGoalMeasure::LongestRun: return TEXT("Clock");
	case EGoalMeasure::Runs: return TEXT("Flag");
	case EGoalMeasure::Bosses: return TEXT("Bell");
	case EGoalMeasure::BossKindsInRun: return TEXT("Star");
	case EGoalMeasure::Flowers: return TEXT("Flower");
	default: return TEXT("Skull");
	}
}
