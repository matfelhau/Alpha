#include "WaveSim.h"

#include "../HordeSim.h"
#include "../SlashSim.h"

void FWaveSim::Reset()
{
	Struck.Init(false, FHordeSim::MaxSlots);
	bActive = false;
}

void FWaveSim::Launch(const FVector2f& InCenter, float InFacing, float InArc, float InStartRadius, float InDamage)
{
	Struck.Init(false, FHordeSim::MaxSlots);
	Center = InCenter;
	Facing = InFacing;
	Arc = InArc;
	StartRadius = InStartRadius;
	Radius = InStartRadius;
	LastRadius = InStartRadius;
	Damage = InDamage;
	Age = 0.f;
	bActive = true;
}

bool FWaveSim::Step(float DeltaSeconds)
{
	if (!bActive) { return false; }
	// Steget som naar fram til kanten, treffer fortsatt. Den forsvinner i steget etter.
	if (Age >= WaveNumbers::LifeTime) { bActive = false; return false; }
	Age = FMath::Min(Age + FMath::Max(0.f, DeltaSeconds), WaveNumbers::LifeTime);
	LastRadius = Radius;
	Radius = StartRadius * FMath::Lerp(1.f, WaveNumbers::Reach, Age / WaveNumbers::LifeTime);
	return true;
}

bool FWaveSim::Reaches(const FVector2f& Offset, float EnemyRadius) const
{
	const float Distance = Offset.Size();
	if (Distance + EnemyRadius < LastRadius || Distance - EnemyRadius > Radius) { return false; }
	return SlashNumbers::IsInArc(Offset, EnemyRadius, Facing, Arc);
}
