#include "HavenPlan.h"

#include "Math/RandomStream.h"

FVector2f HavenPlan::GetSpot(int32 Spot)
{
	static const FVector2f Spots[NumSpots] = { { 0.f, 8.f }, { 60.f, -112.f }, { 60.f, 128.f }, { 220.f, -52.f }, { 220.f, 78.f } };
	return Spots[FMath::Clamp(Spot, 0, NumSpots - 1)];
}

float HavenPlan::GetYaw(const FVector2f& Place)
{
	return 180.f + FMath::Clamp(Place.Y * 0.16f, -20.f, 20.f);
}

const TCHAR* HavenPlan::GetPath(EHavenModel Model)
{
	switch (Model)
	{
	case EHavenModel::Tree: return TEXT("Trees/SM_Tree_Broadleaf_1");
	case EHavenModel::Birch: return TEXT("Trees/SM_Tree_Birch_1");
	case EHavenModel::Bush: return TEXT("Foliage/SM_Fol_Bush_1");
	case EHavenModel::Boulder: return TEXT("Stones/SM_Stone_Boulder_1");
	case EHavenModel::FlowerA: return TEXT("Foliage/SM_Fol_Flower_Clump_1");
	case EHavenModel::FlowerB: return TEXT("Foliage/SM_Fol_Flower_Clump_2");
	case EHavenModel::FlowerC: return TEXT("Foliage/SM_Fol_Flower_Clump_3");
	default: return TEXT("Stones/SM_Stone_1");
	}
}

TArray<FHavenProp> HavenPlan::GetProps(int32 Level, const FHavenBook& Book)
{
	using EModel = EHavenModel;
	TArray<FHavenProp> Props;
	FRandomStream Random(23);
	auto Add = [&Props, &Random](EModel Model, float X, float Y, float Scale) { Props.Add({ Model, FVector2f(X, Y), static_cast<float>(Random.FRandRange(0.f, 360.f)), Scale }); };
	/** Blomster i en klynge. */
	auto Bed = [&Add, &Random](float X, float Y, float Reach, int32 Num)
	{
		for (int32 Index = 0; Index < Num; ++Index)
		{
			Add(static_cast<EModel>(static_cast<int32>(EModel::FlowerA) + Random.RandRange(0, 2)), X + Random.FRandRange(-Reach, Reach), Y + Random.FRandRange(-Reach, Reach), Random.FRandRange(1.f, 1.5f));
		}
	};
	// Hjemmet er det store treet, og det staar der fra start.
	Add(EModel::Tree, 980.f, -150.f, 1.5f);
	Add(EModel::Bush, 620.f, -390.f, 1.f);
	Add(EModel::Bush, 660.f, 420.f, 1.1f);
	Add(EModel::Birch, 1250.f, 620.f, 1.1f);
	Add(EModel::Birch, 1180.f, -760.f, 1.f);

	// Nye bed for hvert nivaa, fra midten og utover.
	const FVector2f Beds[HavenRules::MaxLevel] = { { 420.f, -190.f }, { 440.f, 210.f }, { 330.f, -330.f }, { 350.f, 340.f }, { 620.f, 20.f } };
	for (int32 Index = 0; Index < FMath::Clamp(Level, 1, HavenRules::MaxLevel); ++Index) { Bed(Beds[Index].X, Beds[Index].Y, 70.f, 9); }

	auto IsBuilt = [&Book](EHavenPlace Place) { return Book.Built.Contains(HavenRules::GetKey(Place)); };
	if (IsBuilt(EHavenPlace::Workshop))
	{
		// Arbeidssteinen, med emner rundt.
		Add(EModel::Boulder, 560.f, 330.f, 0.45f);
		for (int32 Index = 0; Index < 4; ++Index) { Add(EModel::Stone, 490.f + 40.f * Index, 400.f + 14.f * (Index % 2), 0.45f); }
	}
	if (IsBuilt(EHavenPlace::Library))
	{
		// Leseplassen: en ring av steiner aa sitte paa under treet.
		constexpr int32 Seats = 6;
		for (int32 Index = 0; Index < Seats; ++Index)
		{
			const float Angle = UE_TWO_PI * Index / Seats;
			Add(EModel::Stone, 720.f + 110.f * FMath::Cos(Angle), -210.f + 110.f * FMath::Sin(Angle), 0.6f);
		}
	}
	if (IsBuilt(EHavenPlace::Stage))
	{
		// Scenen er rammet inn av to bjoerker og en bue av blomster.
		Add(EModel::Birch, 540.f, -250.f, 0.7f);
		Add(EModel::Birch, 540.f, 260.f, 0.7f);
		for (int32 Index = 0; Index < 7; ++Index)
		{
			const float Angle = UE_PI * (Index / 6.f - 0.5f);
			Bed(400.f + 90.f * FMath::Cos(Angle), 190.f * FMath::Sin(Angle), 16.f, 2);
		}
	}
	return Props;
}
