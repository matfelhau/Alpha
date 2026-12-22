#include "StageSim.h"

void FStageSim::Reset(bool bInOn)
{
	bOn = bInOn;
	Reached = bOn ? Start : 0;
	bWaiting = Reached > 0;
	Clock = 0.f;
	ShownAt = -1.f;
}

void FStageSim::Step(float RunTime, bool bCanShow)
{
	Clock = RunTime;
	if (!bOn) { return; }
	while (Reached < StageRules::Num && RunTime >= StageRules::GetStart(Reached))
	{
		++Reached;
		bWaiting = true;
	}
	if (!bWaiting || !bCanShow) { return; }
	bWaiting = false;
	ShownAt = RunTime;
}

float FStageSim::GetNotice() const
{
	if (ShownAt < 0.f) { return 0.f; }
	const float Age = Clock - ShownAt;
	return FMath::Clamp(FMath::Min(Age / 0.2f, (StageRules::NoticeTime - Age) / 0.4f), 0.f, 1.f);
}
