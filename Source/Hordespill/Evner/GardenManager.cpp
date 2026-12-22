#include "GardenManager.h"

#include "../AbilityManager.h"
#include "../EffectManager.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../IldriPawn.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"

namespace GardenLook
{
	constexpr int32 Vines = 5;
	constexpr int32 Petals = 8;
	constexpr float BloomTime = 0.45f;
	constexpr int32 MaxBalls = FFlowerSim::MaxStanding * (Vines + 1 + Petals + 1);
	constexpr int32 MaxCones = FFlowerSim::MaxStanding * Vines;
	constexpr float BurstKick = 0.07f;
}

AGardenManager::AGardenManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	BallMesh = FInstancePool::Make(*this, TEXT("HageKuler"));
	ConeMesh = FInstancePool::Make(*this, TEXT("HageKjegler"));
}

void AGardenManager::BeginPlay()
{
	Super::BeginPlay();
	Balls.SetUp(BallMesh, TEXT("/Engine/BasicShapes/Sphere.Sphere"), GardenLook::MaxBalls);
	Cones.SetUp(ConeMesh, TEXT("/Engine/BasicShapes/Cone.Cone"), GardenLook::MaxCones);
	Blooms.Reserve(FFlowerSim::MaxStanding);
}

void AGardenManager::ResetForRun()
{
	Overgrowth.Reset();
	Chain.Reset();
	Blooms.Reset();
}

FFlowerSim* AGardenManager::FindFlowers() const
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	AEffectManager* Effects = Horde ? Horde->GetEffects() : nullptr;
	return Effects ? &Effects->EditFlowers() : nullptr;
}

int32 AGardenManager::GetFlowerCount() const
{
	const FFlowerSim* Garden = FindFlowers();
	return Garden ? Garden->GetStandingCount() : 0;
}

void AGardenManager::Overgrow(const FVector2f& Center, EHordeDamage Source)
{
	// Juniper kan ikke hjelpe seg selv, saa det er aldri to hager i gang.
	VineSource = Source;
	if (FFlowerSim* Garden = FindFlowers()) { Overgrowth.Begin(Center, *Garden); }
}

bool AGardenManager::Harvest(const FVector2f& Player)
{
	const FFlowerSim* Garden = FindFlowers();
	return Garden && Chain.Begin(Player, *Garden);
}

void AGardenManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	FFlowerSim* Garden = FindFlowers();
	if (!Ildri || !Horde || !Garden) { return; }
	if (!bLinked)
	{
		// Etter evnene, saa et trykk virker i samme bilde.
		bLinked = true;
		AddTickPrerequisiteActor(Horde);
		if (GameMode->GetAbilities()) { AddTickPrerequisiteActor(GameMode->GetAbilities()); }
	}
	Clock = FMath::Fmod(Clock + DeltaSeconds, 1000.f);

	if (!Ildri->IsAlive() || GameMode->IsRunOver())
	{
		Overgrowth.Reset();
		Chain.Reset();
	}
	const FUpgradeFactors& Factors = GameMode->GetFactors();
	AreaScale = Factors.Area;
	Overgrowth.Step(DeltaSeconds, *Garden, [&](const FVector2f& Flower, float Radius)
	{
		const FOvergrowthSettings& Settings = Overgrowth.GetSettings();
		Horde->HitTrail(Flower, Flower, Radius * Factors.Area, Settings.Damage * Factors.Damage, Settings.Interval, EHordeEffect::Rooted, VineSource);
	});
	Chain.Step(DeltaSeconds, *Garden, [&](const FVector2f& Flower, TBitArray<>& Struck)
	{
		const FHarvestSettings& Settings = Chain.GetSettings();
		const float Radius = Settings.Radius * Factors.Area * GameMode->GetUpgrades()->GetWeapon().GetHarvestArea();
		// Uten Bloom, ellers ble alle den dreper til nye blomster. De som staar fast i rankene, blir det fortsatt.
		Horde->HitInCircle(FVector(Flower.X, Flower.Y, 0.0), Radius, Settings.Damage * Factors.Damage, Settings.Knockback, EHordeEffect::None, Struck, [](const FHordeHit&) {}, EHordeDamage::Burst);
		if (Blooms.Num() < FFlowerSim::MaxStanding) { Blooms.Add({ Flower, Radius, 0.f }); }
		Ildri->AddCameraKick(GardenLook::BurstKick);
	});

	Balls.Begin();
	Cones.Begin();
	DrawBlooms();
	DrawVines(*Garden);
	Balls.Flush();
	Cones.Flush();
	for (int32 Index = Blooms.Num() - 1; Index >= 0; --Index)
	{
		Blooms[Index].Age += DeltaSeconds;
		if (Blooms[Index].Age >= GardenLook::BloomTime) { Blooms.RemoveAtSwap(Index, EAllowShrinking::No); }
	}
}

void AGardenManager::DrawVines(const FFlowerSim& Garden)
{
	using namespace ElementLook;
	const double Size = Overgrowth.GetSize();
	if (Size <= 0.01) { return; }
	const FLinearColor LeafColor(Leaf);
	const FLinearColor LightColor(LeafLight);
	const FLinearColor BudColor(Coral);
	const double Reach = Overgrowth.GetSettings().Radius * AreaScale * Size;
	for (const FFlower& Flower : Garden.GetFlowers())
	{
		if (Flower.IsWilting()) { continue; }
		const FVector Ground(Flower.Position.X, Flower.Position.Y, 0.0);
		const double Turn = Flower.Variation * UE_DOUBLE_TWO_PI;
		// Lyst teppe som viser hvor rankene griper.
		Balls.Push(Ground + FVector(0.0, 0.0, 1.0 + Flower.Variation), FVector(Reach * 2.0, Reach * 2.0, 5.0), FQuat::Identity, LightColor, 0.25f);
		for (int32 Vine = 0; Vine < GardenLook::Vines; ++Vine)
		{
			const double Angle = Turn + UE_DOUBLE_TWO_PI * Vine / GardenLook::Vines;
			const double Tall = (Vine % 2 == 0 ? 62.0 : 46.0) * Size * (1.0 + 0.1 * FMath::Sin(Clock * 5.0 + Turn + Vine));
			const double Lean = 0.6 + 0.12 * FMath::Sin(Clock * 3.0 + Vine);
			const FVector Foot = Ground + Around(Angle, Reach * 0.72, 0.0);
			Cones.Push(Foot + FVector(0.0, 0.0, Tall * 0.42), FVector(19.0, 19.0, Tall), LeanOut(Angle, Lean), LeafColor, 0.7f);
			Balls.Push(Foot + Around(Angle, Tall * 0.32, Tall * 0.82), FVector(18.0 * Size), FQuat::Identity, BudColor, 1.f);
		}
	}
}

void AGardenManager::DrawBlooms()
{
	using namespace ElementLook;
	const FLinearColor Colors[] = { FLinearColor(Coral), FLinearColor(Hordespill::Cream) };
	const FLinearColor Core(Hordespill::Yellow);
	for (const FBloomLook& Bloom : Blooms)
	{
		const double Time = Bloom.Age / GardenLook::BloomTime;
		const double Out = 1.0 - FMath::Cube(1.0 - Time);
		const double Fade = 1.0 - Time * Time;
		const FVector Center(Bloom.Center.X, Bloom.Center.Y, 0.0);
		const double Turn = Bloom.Center.X * 0.013 + Bloom.Center.Y * 0.021;
		// Lysglimtet i midten er borte foer kronbladene er fremme.
		const double Flash = FMath::Max(0.0, 1.0 - Time * 2.5);
		if (Flash > 0.0) { Balls.Push(Center + FVector(0.0, 0.0, 40.0), FVector(Bloom.Radius * (0.4 + 0.5 * Out) * Flash), FQuat::Identity, Core, 2.4f); }
		for (int32 Petal = 0; Petal < GardenLook::Petals; ++Petal)
		{
			const double Angle = Turn + UE_DOUBLE_TWO_PI * Petal / GardenLook::Petals + Time * 0.7;
			const double Height = 24.0 + 95.0 * FMath::Sin(Time * UE_DOUBLE_PI);
			const FQuat Rotation = FQuat(FVector::UpVector, Angle) * FQuat(FVector::RightVector, -0.4 + Time * 1.6);
			Balls.Push(Center + Around(Angle, Bloom.Radius * Out * 0.9, Height), FVector(52.0, 30.0, 9.0) * Fade, Rotation, Colors[Petal % 2], 1.2f);
		}
	}
}
