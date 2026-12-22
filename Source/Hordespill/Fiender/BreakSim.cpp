#include "BreakSim.h"

bool FBossBreak::Step(float DeltaSeconds, float Lost, float Edge)
{
	using namespace BreakRules;
	if (IsBroken())
	{
		BrokenLeft = FMath::Max(0.f, BrokenLeft - DeltaSeconds);
		return false;
	}
	if (Edge > FarRange) { Fill = FMath::Max(0.f, Fill - Drain * DeltaSeconds); }
	else if (Edge <= CloseRange && Lost > 0.f) { Fill += Lost / (Need * FMath::Pow(NeedGrowth, static_cast<float>(Count))); }
	if (Fill < 1.f) { return false; }
	Fill = 0.f;
	BrokenLeft = BrokenTime;
	++Count;
	return true;
}
