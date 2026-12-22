#include "ReapSim.h"

#include "HordeSim.h"

void FReapSim::Reset()
{
	Flowers.Reset();
	Struck.Init(false, FHordeSim::MaxSlots);
	Cooldown = 0.f;
	SwingAge = 1000.f;
	Planted = 0;
	bStriking = false;
}

bool FReapSim::TickTrigger(float DeltaSeconds, bool bHasTarget, const FVector2f& Direction)
{
	Cooldown -= FMath::Max(0.f, DeltaSeconds);
	if (Cooldown > 0.f) { return false; }
	if (!bHasTarget)
	{
		// Klar, men sparer ikke opp flere sveip.
		Cooldown = 0.f;
		return false;
	}
	// Tar med resten, saa takten er lik ved alle bildefrekvenser. Etter et langt hakk kommer bare ett sveip.
	Cooldown = FMath::Max(Cooldown + Settings.Interval, 0.f);
	SwingAge = 0.f;
	Facing = FMath::Atan2(Direction.Y, Direction.X);
	Struck.Init(false, FHordeSim::MaxSlots);
	bStriking = true;
	return true;
}

bool FReapSim::Advance(float DeltaSeconds)
{
	SwingAge = FMath::Min(SwingAge + FMath::Max(0.f, DeltaSeconds), 1000.f);
	const bool bCanHit = bStriking;
	// Slaar ogsaa i bildet der sveipet blir ferdig.
	if (SwingAge >= Settings.SwingTime) { bStriking = false; }
	return bCanHit;
}

bool FReapSim::HasPassed(const FVector2f& Offset, float EnemyRadius) const
{
	const float Distance = Offset.Size();
	if (Distance <= EnemyRadius) { return true; }
	const float HalfWidth = FMath::Asin(FMath::Min(1.f, EnemyRadius / Distance));
	// Vinkel fra starten av buen, 0..2pi.
	float Along = FMath::Fmod(FMath::Atan2(Offset.Y, Offset.X) - GetStartAngle(), UE_TWO_PI);
	if (Along < 0.f) { Along += UE_TWO_PI; }
	return Along - HalfWidth <= GetArc() * GetProgress() || Along + HalfWidth >= UE_TWO_PI;
}

void FReapSim::Plant(const FVector2f& Position)
{
	if (Settings.MaxFlowers <= 0) { return; }
	while (Flowers.Num() >= Settings.MaxFlowers) { Flowers.RemoveAt(0, EAllowShrinking::No); }
	FReapFlower& Flower = Flowers.AddDefaulted_GetRef();
	Flower.Position = Position;
	Flower.Variation = FMath::Frac(++Planted * 0.618034f);
}

void FReapSim::AgeFlowers(float DeltaSeconds)
{
	for (FReapFlower& Flower : Flowers) { Flower.Age += FMath::Max(0.f, DeltaSeconds); }
}
