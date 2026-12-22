#include "GardenSim.h"

void FOvergrowthSim::Begin(const FVector2f& Center, FFlowerSim& Garden)
{
	Age = 0.f;
	SincePulse = Pulse;
	constexpr float Limit = Hordespill::ArenaHalfSize - 60.f;
	for (int32 Index = 0; Index < Settings.Flowers; ++Index)
	{
		// Solsikkemoenster, saa de staar jevnt fordelt.
		const float Angle = Index * 2.4f;
		const float Out = Settings.PlantRadius * FMath::Sqrt((Index + 0.5f) / Settings.Flowers);
		const FVector2f Place = Center + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Out;
		Garden.Plant(FVector2f(FMath::Clamp(Place.X, -Limit, Limit), FMath::Clamp(Place.Y, -Limit, Limit)));
	}
}

void FOvergrowthSim::Step(float DeltaSeconds, const FFlowerSim& Garden, TFunctionRef<void(const FVector2f& Flower, float Radius)> Strike)
{
	if (!IsGrowing() || !(DeltaSeconds > 0.f)) { return; }
	Age += DeltaSeconds;
	SincePulse += DeltaSeconds;
	if (SincePulse >= Pulse)
	{
		// Et langt bilde gir ett slag. Skaden har sin egen takt per fiende.
		SincePulse = FMath::Fmod(SincePulse, Pulse);
		// Kopi, for Strike kan plante nye mens vi gaar gjennom dem.
		Places.Reset();
		for (const FFlower& Flower : Garden.GetFlowers())
		{
			if (!Flower.IsWilting()) { Places.Add(Flower.Position); }
		}
		const float Radius = Settings.Radius * FMath::Min(1.f, Age / Settings.GrowTime);
		for (const FVector2f& Place : Places) { Strike(Place, Radius); }
	}
	if (Age >= Settings.Time) { Age = -1.f; }
}

float FOvergrowthSim::GetSize() const
{
	if (!IsGrowing()) { return 0.f; }
	return FMath::Min(1.f, Age / Settings.GrowTime) * FMath::Clamp((Settings.Time - Age) / 0.4f, 0.f, 1.f);
}

bool FHarvestSim::Begin(const FVector2f& Player, const FFlowerSim& Garden)
{
	Reset();
	Age = 0.f;
	for (const FFlower& Flower : Garden.GetFlowers())
	{
		if (!Flower.IsWilting()) { Fuses.Add({ Flower.Position, Flower.Id, UE_BIG_NUMBER }); }
	}
	if (Fuses.Num() == 0) { return false; }
	for (TBitArray<>& Marks : Struck) { Marks.Init(false, FHordeSim::MaxSlots); }

	// Hver blomst tennes av den som naar den foerst. Hoeyst 200 blomster, og bare naar evnen brukes.
	FVector2f From = Player;
	float Time = 0.f;
	for (int32 Done = 0; Done < Fuses.Num(); ++Done)
	{
		int32 Nearest = Done;
		for (int32 Index = Done; Index < Fuses.Num(); ++Index)
		{
			FFuse& Fuse = Fuses[Index];
			Fuse.Time = FMath::Min(Fuse.Time, FMath::Min(Settings.MaxTime, Time + GetDelay(FVector2f::DistSquared(Fuse.Position, From))));
			if (Fuse.Time < Fuses[Nearest].Time) { Nearest = Index; }
		}
		const FFuse Lit = Fuses[Nearest];
		Fuses[Nearest] = Fuses[Done];
		Fuses[Done] = Lit;
		From = Lit.Position;
		Time = Lit.Time;
	}
	return true;
}

void FHarvestSim::Step(float DeltaSeconds, FFlowerSim& Garden, TFunctionRef<void(const FVector2f& Flower, TBitArray<>& Struck)> Burst)
{
	if (!IsRunning() || !(DeltaSeconds > 0.f)) { return; }
	Age += DeltaSeconds;
	while (IsRunning() && Fuses[Next].Time <= Age)
	{
		const FFuse Fuse = Fuses[Next];
		TBitArray<>& Marks = Struck[Next % FHarvestSettings::MaxHits];
		++Next;
		// Kan ha visnet fordi hagen ble full. Den gaar av likevel.
		Garden.Pick(Fuse.Id);
		Burst(Fuse.Position, Marks);
		if (Settings.RegrowEvery > 0 && Next % Settings.RegrowEvery == 0) { Garden.Plant(Fuse.Position); }
	}
}
