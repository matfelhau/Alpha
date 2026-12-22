#include "BondSim.h"

int32 BondRules::GetLevel(int32 RunsPlayed)
{
	int32 Level = 1;
	while (Level < MaxLevel && RunsPlayed >= Runs[Level]) { ++Level; }
	return Level;
}

float BondRules::GetProgress(int32 RunsPlayed)
{
	const int32 Level = GetLevel(RunsPlayed);
	if (Level >= MaxLevel) { return 1.f; }
	const int32 From = Runs[Level - 1];
	return FMath::Clamp(static_cast<float>(RunsPlayed - From) / (Runs[Level] - From), 0.f, 1.f);
}

int32 BondRules::GetRunsLeft(int32 RunsPlayed, int32 Level)
{
	return FMath::Max(0, Runs[FMath::Clamp(Level, 1, MaxLevel) - 1] - FMath::Max(0, RunsPlayed));
}

TConstArrayView<FBondGift> BondRules::GetGifts()
{
	static const FBondGift Gifts[] = {
		{ 1, EBondGift::Chapter, 0 },
		{ 2, EBondGift::Chapter, 1 },
		{ 3, EBondGift::Pose, 2 },
		{ 4, EBondGift::Chapter, 2 },
		{ 5, EBondGift::Chapter, 3 },
	};
	return Gifts;
}

int32 BondRules::GetLevelFor(EBondGift Kind, int32 Index)
{
	for (const FBondGift& Gift : GetGifts())
	{
		if (Gift.Kind == Kind && Gift.Index == Index) { return Gift.Level; }
	}
	return 1;
}

bool BondRules::IsOpen(EBondGift Kind, int32 Index, int32 RunsPlayed)
{
	return GetLevel(RunsPlayed) >= GetLevelFor(Kind, Index);
}
