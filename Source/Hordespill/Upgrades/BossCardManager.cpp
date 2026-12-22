#include "BossCardManager.h"

#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../HordeSim.h"
#include "../IldriPawn.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "UpgradeSim.h"

namespace BossCardLook
{
	constexpr int32 RingParts = 56;
	constexpr int32 Motes = 26;
	const FColor Bronze(0xFF, 0xC4, 0x5C);
	const FColor Lamp(0xFF, 0xE2, 0x9A);
}

ABossCardManager::ABossCardManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	BallMesh = FInstancePool::Make(*this, TEXT("BosskortKuler"));
}

void ABossCardManager::BeginPlay()
{
	Super::BeginPlay();
	Balls.SetUp(BallMesh, TEXT("/Engine/BasicShapes/Sphere.Sphere"), BossCardLook::RingParts + BossCardLook::Motes);
	Rung.Init(false, FHordeSim::MaxSlots);
	Dusted.Init(false, FHordeSim::MaxSlots);
}

void ABossCardManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Ildri || !Horde) { return; }
	if (!bLinked)
	{
		bLinked = true;
		AddTickPrerequisiteActor(Ildri);
		AddTickPrerequisiteActor(Horde);
	}
	Clock = FMath::Fmod(Clock + DeltaSeconds, 1000.f);
	const FUpgradeFactors& Factors = GameMode->GetFactors();
	const bool bFighting = Ildri->IsAlive() && !GameMode->IsRunOver();
	const FVector Body = Ildri->GetActorLocation();
	Sim.Step(DeltaSeconds, bFighting && Factors.bToll, bFighting && Factors.bLanternDust);
	if (Sim.HasTolled())
	{
		TollCenter = Body;
		Rung.Init(false, FHordeSim::MaxSlots);
	}
	if (bFighting && Sim.IsRinging())
	{
		Horde->HitInCircle(TollCenter, SpecialRules::TollRadius * Sim.GetRing(), SpecialRules::TollDamage * Factors.Damage, SpecialRules::TollKnockback, EHordeEffect::None, Rung, [](const FHordeHit&) {}, EHordeDamage::Other);
	}
	if (Sim.HasDusted())
	{
		Dusted.Init(false, FHordeSim::MaxSlots);
		Horde->HitInCircle(Body, SpecialRules::DustRadius, SpecialRules::DustDamage * Factors.Damage, 0.f, EHordeEffect::None, Dusted, [](const FHordeHit&) {}, EHordeDamage::Other);
	}

	Balls.Begin();
	if (Sim.IsRinging()) { DrawToll(TollCenter); }
	if (bFighting && Factors.bLanternDust) { DrawDust(Body); }
	Balls.Flush();
}

void ABossCardManager::DrawToll(const FVector& Center)
{
	using namespace BossCardLook;
	const double Radius = SpecialRules::TollRadius * Sim.GetRing();
	const double Size = 1.0 - 0.8 * Sim.GetRing();
	for (int32 Part = 0; Part < RingParts; ++Part)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Part / RingParts;
		const FVector Spot = FVector(Center.X, Center.Y, 0.0) + ElementLook::Around(Angle, Radius, 24.0);
		Balls.Push(Spot, FVector(30.0, 62.0, 26.0) * Size, FQuat(FVector::UpVector, Angle), FLinearColor(Bronze), 1.6f);
	}
}

void ABossCardManager::DrawDust(const FVector& Center)
{
	using namespace BossCardLook;
	for (int32 Mote = 0; Mote < Motes; ++Mote)
	{
		// Smaa lys som driver sakte rundt henne, jevnt fordelt ut til kanten.
		const double Out = SpecialRules::DustRadius * FMath::Sqrt((Mote + 0.5) / Motes);
		const double Angle = Mote * 2.4 + Clock * (0.9 - 0.4 * Mote / Motes);
		const double Height = 45.0 + 30.0 * FMath::Sin(Clock * 1.6 + Mote * 1.7);
		const FVector Spot = FVector(Center.X, Center.Y, 0.0) + ElementLook::Around(Angle, Out, Height);
		Balls.Push(Spot, FVector(13.0 + 4.0 * FMath::Sin(Clock * 3.0 + Mote)), FQuat::Identity, FLinearColor(Lamp), 2.f);
	}
}
