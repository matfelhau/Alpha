#include "ChestSim.h"

void FChestSim::Reset(int32 Seed)
{
	Random.Initialize(Seed);
	Chests.Reset();
	Dropped = 0;
}

void FChestSim::Drop(const FVector2f& Position, EHordeKind Boss)
{
	constexpr float Limit = Hordespill::ArenaHalfSize - ChestRules::EdgeMargin;
	FHordeChest Chest;
	Chest.Position = FVector2f(FMath::Clamp(Position.X, -Limit, Limit), FMath::Clamp(Position.Y, -Limit, Limit));
	Chest.Boss = Boss;
	Chest.Round = Dropped++;
	Chests.Add(Chest);
}

void FChestSim::Step(float DeltaSeconds)
{
	for (FHordeChest& Chest : Chests) { Chest.Age += DeltaSeconds; }
}

int32 FChestSim::RollCount()
{
	const float Roll = Random.FRand();
	return Roll < ChestRules::Five ? 5 : Roll < ChestRules::Five + ChestRules::Three ? 3 : 1;
}

bool FChestSim::TryOpen(const FVector2f& Player, int32& OutCount, FHordeChest& OutChest)
{
	for (int32 Index = 0; Index < Chests.Num(); ++Index)
	{
		if (Chests[Index].Age < ChestRules::LandTime || (Chests[Index].Position - Player).SizeSquared() > FMath::Square(ChestRules::OpenDistance)) { continue; }
		OutChest = Chests[Index];
		OutCount = RollCount();
		Chests.RemoveAt(Index);
		return true;
	}
	return false;
}

TArray<int32> FChestSim::Arrange(const TArray<int32>& Stars)
{
	// Fra faerrest til flest: annenhver gang ytterst til venstre og ytterst til hoeyre, saa den siste havner i midten.
	TArray<int32> Sorted;
	for (int32 Index = 0; Index < Stars.Num(); ++Index)
	{
		int32 Place = Sorted.Num();
		while (Place > 0 && Stars[Sorted[Place - 1]] > Stars[Index]) { --Place; }
		Sorted.Insert(Index, Place);
	}
	TArray<int32> Row;
	Row.Init(0, Stars.Num());
	for (int32 Index = 0; Index < Sorted.Num(); ++Index) { Row[Index % 2 == 0 ? Index / 2 : Stars.Num() - 1 - Index / 2] = Sorted[Index]; }
	return Row;
}

float FChestSim::GetCardTime(int32 Place, int32 Num)
{
	// Samme rekkefoelge som i Arrange.
	const int32 Order = Place < (Num + 1) / 2 ? Place * 2 : (Num - 1 - Place) * 2 + 1;
	return ChestRules::FirstCard + ChestRules::CardPause * static_cast<float>(Order) + (Num > 1 && Order == Num - 1 ? ChestRules::BestPause : 0.f);
}
