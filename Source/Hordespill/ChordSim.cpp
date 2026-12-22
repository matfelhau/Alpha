#include "ChordSim.h"

void FChordSim::Play(const FVector2f& Center, int64 Beat, float Age, float Area)
{
	FChordRing& Ring = Rings.AddDefaulted_GetRef();
	Ring.Center = Center;
	Ring.Beat = Beat;
	Ring.Area = Area;
	Ring.Age = FMath::Max(0.f, Age);
	Ring.Struck.Init(false, FHordeSim::MaxSlots);
}

void FChordSim::Step(float DeltaSeconds, FStrike Strike)
{
	const float LastAge = GetReachTime() + Settings.FadeTime;
	for (int32 Index = Rings.Num() - 1; Index >= 0; --Index)
	{
		FChordRing& Ring = Rings[Index];
		// Slaar ogsaa i bildet der ringen naar helt ut, selv om bildet varer lenge.
		const bool bSpreading = Ring.Age <= GetReachTime();
		Ring.Age += FMath::Max(0.f, DeltaSeconds);
		if (bSpreading) { Strike(Ring, GetRadius(Ring)); }
		if (Ring.Age >= LastAge) { Rings.RemoveAt(Index); }
	}
}
