#include "FlowerSim.h"

void FFlowerSim::Reset()
{
	Flowers.Reset();
	Standing = 0;
	Planted = 0;
}

bool FFlowerSim::IsFree(const FVector2f& Position) const
{
	for (const FFlower& Flower : Flowers)
	{
		if (!Flower.IsWilting() && FVector2f::DistSquared(Flower.Position, Position) < Spacing * Spacing) { return false; }
	}
	return true;
}

void FFlowerSim::Plant(const FVector2f& Position)
{
	if (Standing >= MaxStanding)
	{
		for (FFlower& Flower : Flowers)
		{
			if (Flower.IsWilting()) { continue; }
			Flower.Wilt = UE_SMALL_NUMBER;
			--Standing;
			break;
		}
	}
	// De eldste visner allerede, saa den foerste er aldri en som staar.
	if (Flowers.Num() >= MaxFlowers) { Flowers.RemoveAt(0, EAllowShrinking::No); }

	FFlower Flower;
	Flower.Position = Position;
	// Spiral utover til det er plass. Etter noen forsoek faar de heller staa tett.
	for (int32 Try = 1; Try <= 16 && !IsFree(Flower.Position); ++Try)
	{
		const float Angle = Try * 2.4f;
		Flower.Position = Position + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * (Spacing * 0.75f * FMath::Sqrt(static_cast<float>(Try)));
	}
	Flower.Id = ++Planted;
	Flower.Variation = FMath::Frac(Flower.Id * 0.618034f);
	Flowers.Add(Flower);
	++Standing;
}

void FFlowerSim::Step(float DeltaSeconds)
{
	if (!(DeltaSeconds > 0.f)) { return; }
	for (int32 Index = Flowers.Num() - 1; Index >= 0; --Index)
	{
		FFlower& Flower = Flowers[Index];
		Flower.Age += DeltaSeconds;
		if (!Flower.IsWilting()) { continue; }
		Flower.Wilt += DeltaSeconds;
		// Rekkefoelgen er alderen, saa den beholdes.
		if (Flower.Wilt >= WiltTime) { Flowers.RemoveAt(Index, EAllowShrinking::No); }
	}
}

bool FFlowerSim::Pick(int32 Id)
{
	const int32 Index = Flowers.IndexOfByPredicate([Id](const FFlower& Flower) { return Flower.Id == Id; });
	if (Index == INDEX_NONE) { return false; }
	if (!Flowers[Index].IsWilting()) { --Standing; }
	Flowers.RemoveAt(Index, EAllowShrinking::No);
	return true;
}

float FFlowerSim::GetSize(const FFlower& Flower)
{
	// Litt over full stoerrelse foer den roer seg.
	const float Grow = FMath::Clamp(Flower.Age / GrowTime, 0.f, 1.f);
	const float Bounce = Grow + 0.35f * FMath::Sin(Grow * UE_PI);
	return Bounce * (1.f - FMath::Clamp(Flower.Wilt / WiltTime, 0.f, 1.f));
}
