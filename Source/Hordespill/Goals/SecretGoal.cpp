#include "SecretGoal.h"

namespace
{
	double Read(ESecretMeasure Measure, const FSecretFacts& Facts)
	{
		switch (Measure)
		{
		case ESecretMeasure::StillSeconds: return Facts.StillSeconds;
		case ESecretMeasure::UnhurtSeconds: return Facts.UnhurtSeconds;
		case ESecretMeasure::LowestHealth: return Facts.LowestHealth;
		case ESecretMeasure::ShortestRun: return Facts.ShortestRun;
		case ESecretMeasure::Distance: return Facts.Distance;
		case ESecretMeasure::MostAlive: return Facts.MostAlive;
		case ESecretMeasure::MinuteKills: return Facts.MinuteKills;
		case ESecretMeasure::Bells: return Facts.Bells;
		}
		return 0.0;
	}
}

TConstArrayView<FSecretGoal> SecretGoals::GetAll()
{
	static const FSecretGoal Secrets[] =
	{
		{ TEXT("StandStill"), ESecretMeasure::StillSeconds, 60.0, TEXT("Stand Still"), TEXT("Why run at all?"), TEXT("Did not move for a whole minute") },
		{ TEXT("TwelveBells"), ESecretMeasure::Bells, 12.0, TEXT("Twelve Bells"), TEXT("Count the bells."), TEXT("Beat The Bellwether 12 times") },
		{ TEXT("CloseCall"), ESecretMeasure::LowestHealth, 5.0, TEXT("Close Call"), TEXT("It is not over yet."), TEXT("Came back from 5% health") },
		{ TEXT("NotAScratch"), ESecretMeasure::UnhurtSeconds, 180.0, TEXT("Not a Scratch"), TEXT("They can't touch her."), TEXT("Took no damage for three minutes") },
		{ TEXT("ShortStory"), ESecretMeasure::ShortestRun, 30.0, TEXT("Short Story"), TEXT("Well, that was quick."), TEXT("Fell within 30 seconds") },
		{ TEXT("LongWalk"), ESecretMeasure::Distance, 3000.0, TEXT("Long Walk"), TEXT("Good shoes help."), TEXT("Walked 3 km in one run") },
		{ TEXT("FullHouse"), ESecretMeasure::MostAlive, 1000.0, TEXT("Full House"), TEXT("Let them all come."), TEXT("Had 1,000 enemies around at once") },
		{ TEXT("BusyMinute"), ESecretMeasure::MinuteKills, 500.0, TEXT("Busy Minute"), TEXT("Sixty seconds is plenty."), TEXT("Defeated 500 enemies in a minute") },
	};
	return Secrets;
}

bool SecretGoals::IsFound(const FSecretGoal& Secret, const FSecretFacts& Facts)
{
	const double Value = Read(Secret.Measure, Facts);
	const bool bLowest = Secret.Measure == ESecretMeasure::LowestHealth || Secret.Measure == ESecretMeasure::ShortestRun;
	return Value > 0.0 && (bLowest ? Value <= Secret.Target : Value >= Secret.Target);
}

int32 SecretGoals::CountFound(const FSecretFacts& Facts)
{
	int32 Count = 0;
	for (const FSecretGoal& Secret : GetAll()) { if (IsFound(Secret, Facts)) { ++Count; } }
	return Count;
}
