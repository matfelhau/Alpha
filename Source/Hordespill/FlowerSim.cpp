#include "FlowerSim.h"

void FFlowerSim::Reset()
{
	Flowers.Reset();
	Standing = 0;
	Planted = 0;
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
	Flower.Variation = FMath::Frac(++Planted * 0.618034f);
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

float FFlowerSim::GetSize(const FFlower& Flower)
{
	// Litt over full stoerrelse foer den roer seg.
	const float Grow = FMath::Clamp(Flower.Age / GrowTime, 0.f, 1.f);
	const float Bounce = Grow + 0.35f * FMath::Sin(Grow * UE_PI);
	return Bounce * (1.f - FMath::Clamp(Flower.Wilt / WiltTime, 0.f, 1.f));
}
