#include "DangerSim.h"

float DangerRules::GetPaidSeconds(float Seconds)
{
	float Paid = 0.f;
	for (int32 Index = 0; Index < NumLevels; ++Index)
	{
		const float End = Index + 1 < NumLevels ? FMath::Min(Seconds, Levels[Index + 1].Start) : Seconds;
		Paid += FMath::Max(0.f, End - Levels[Index].Start) * Levels[Index].Reward;
	}
	return Paid;
}

void FDangerSim::SetStart(int32 InLevel, bool bInClimbs)
{
	Start = FMath::Clamp(InLevel, 1, DangerRules::NumLevels);
	bClimbs = bInClimbs;
}

void FDangerSim::Reset()
{
	Level = Start;
	Clock = 0.f;
	Earned = 0.0;
	// En runde som starter hoeyere, sier fra med en gang.
	RaisedAt = Start > 1 ? 0.f : -1.f;
}

void FDangerSim::Step(float RunTime)
{
	const float Passed = RunTime - Clock;
	if (Passed <= 0.f) { return; }
	Earned += static_cast<double>(Passed) * GetReward();
	Clock = RunTime;
	if (!bClimbs) { return; }
	int32 Steps = 0;
	while (Steps + 1 < DangerRules::NumLevels && RunTime >= DangerRules::Levels[Steps + 1].Start) { ++Steps; }
	const int32 Wanted = FMath::Min(Start + Steps, DangerRules::NumLevels);
	if (Wanted <= Level) { return; }
	Level = Wanted;
	RaisedAt = RunTime;
}

float FDangerSim::GetNotice() const
{
	if (RaisedAt < 0.f) { return 0.f; }
	const float Age = Clock - RaisedAt;
	return FMath::Clamp(FMath::Min(Age / 0.2f, (DangerRules::NoticeTime - Age) / 0.4f), 0.f, 1.f);
}
