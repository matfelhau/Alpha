#include "ChordManager.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HordeGameMode.h"
#include "HordeManager.h"
#include "HordeRoster.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "LandskapActor.h"
#include "Materials/MaterialInterface.h"
#include "Upgrades/HordeUpgrades.h"

namespace ChordLook
{
	const FName Ability(TEXT("PowerChord"));
	const FColor Pink(0xFF, 0x2E, 0x9A);
	const FColor Lemon(0xFF, 0xE8, 0x3C);

	/** Plass til ekkoene i Wall of Sound ogsaa. */
	constexpr int32 MaxRings = 14;
	constexpr int32 Segments = 72;
	/** Per segment: en flat bit av ringen og en stav. */
	constexpr int32 PartsPerSegment = 2;
	constexpr int32 MaxParts = MaxRings * Segments * PartsPerSegment;
	constexpr float Lift = 34.f;
	constexpr float HitKick = 0.05f;
	constexpr float KillKick = 0.14f;
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
}

AChordManager::AChordManager()
{
	PrimaryActorTick.bCanEverTick = true;
	Bars = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Lydring"));
	SetRootComponent(Bars);
	Bars->SetMobility(EComponentMobility::Movable);
	Bars->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bars->SetGenerateOverlapEvents(false);
	Bars->SetCanEverAffectNavigation(false);
	Bars->SetCastShadow(false);
	Bars->bDisableCollision = true;
	Bars->bReceivesDecals = false;
	Bars->bAffectDistanceFieldLighting = false;
	Bars->bAffectDynamicIndirectLighting = false;
}

void AChordManager::BeginPlay()
{
	Super::BeginPlay();
	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))) { Bars->SetStaticMesh(Cube); }
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath)) { Bars->SetMaterial(0, Material); }
	Transforms.Init(ChordLook::Hidden, ChordLook::MaxParts);
	Data.Init(0.f, ChordLook::MaxParts * Hordespill::ToonCustomDataFloats);
	Bars->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Bars->AddInstances(Transforms, false, false, false);
}

void AChordManager::ResetForRun()
{
	Sim.Reset();
	Rhythm.Reset();
	Draw();
}

void AChordManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Ildri || !Horde) { return; }
	if (!bLinked)
	{
		// Etter takten, spilleren og horden.
		bLinked = true;
		AddTickPrerequisiteActor(GameMode);
		AddTickPrerequisiteActor(Ildri);
		AddTickPrerequisiteActor(Horde);
	}

	const FChordSettings& Settings = Sim.GetSettings();
	const FUpgradeFactors& Factors = GameMode->GetFactors();
	const float Knockback = Settings.Knockback * GameMode->GetUpgrades()->GetWeapon().GetKnockback();
	bool bHit = false;
	bool bKilled = false;
	auto Strike = [&](FChordRing& Ring, float Radius)
	{
		Horde->HitInCircle(FVector(FVector2D(Ring.Center), 0.0), Radius, Sim.GetDamage(Factors) * Ring.Strength, Knockback, EHordeEffect::Resonance, Ring.Struck, [&](const FHordeHit& Hit)
		{
			bHit = true;
			bKilled |= Hit.bKilled;
		});
	};
	Sim.Step(DeltaSeconds, Strike);

	const FBeatClock& Beat = GameMode->GetBeat();
	if (UHordeSelection::HasAbility(this, ChordLook::Ability) && Ildri->IsAlive() && !GameMode->IsRunOver())
	{
		Ildri->SetTimeToCast(Beat.GetTimeToNext());
		Rhythm.Advance(Beat, Factors.AttackSpeed, [&](int32 BeatsBack, float Age)
		{
			const FWeaponAttack Attack = GameMode->GetUpgrades()->GetWeapon().NextAttack();
			Sim.Play(FVector2f(FVector2D(Ildri->GetActorLocation())), Beat.GetBeat() - BeatsBack, Age, Factors.Area * Attack.Area);
			Sim.PlayEchoes(Attack.Echoes, FusionRules::EchoDelay, FusionRules::EchoDamage);
			Ildri->NotifyCast(FVector::ZeroVector);
		});
	}
	if (bHit) { Ildri->AddCameraKick(bKilled ? ChordLook::KillKick : ChordLook::HitKick); }
	Draw();
}

void AChordManager::Draw()
{
	using namespace ChordLook;
	if (Transforms.Num() == 0) { return; }
	int32 Used = 0;
	auto Push = [this, &Used](const FTransform& Transform, const FLinearColor& Color, float Glow)
	{
		if (Used >= MaxParts) { return; }
		Transforms[Used] = Transform;
		float* Values = &Data[Used * Hordespill::ToonCustomDataFloats];
		Values[0] = Color.R;
		Values[1] = Color.G;
		Values[2] = Color.B;
		Values[3] = 0.f;
		Values[4] = Glow;
		++Used;
	};

	for (const FChordRing& Ring : Sim.GetRings())
	{
		if (!FChordSim::HasStarted(Ring)) { continue; }
		const float Radius = Sim.GetRadius(Ring);
		const float Fade = Sim.GetFade(Ring);
		const bool bEven = Ring.Beat % 2 == 0;
		const FLinearColor Main(bEven ? Pink : Lemon);
		const FLinearColor Second(bEven ? Lemon : Pink);
		const double Length = UE_DOUBLE_TWO_PI * Radius / Segments * 1.12;
		for (int32 Index = 0; Index < Segments; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Index / Segments;
			const FVector Out(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
			const FQuat Turn(FVector::UpVector, Angle);
			FVector Location = FVector(FVector2D(Ring.Center), 0.0) + Out * Radius;
			Location.Z = Landskap::Height(static_cast<float>(Location.X), static_cast<float>(Location.Y)) + Lift;
			Push(FTransform(Turn, Location, FVector(16.0 * Fade, Length, 7.0 * Fade) / 100.0), Main, 1.8f);
			if (Index % 2 != 0) { continue; }
			// Ulik hoeyde rundt ringen, og nytt moenster hvert slag.
			const double Wave = 0.5 + 0.5 * FMath::Sin(Index * 1.9 + Ring.Beat * 2.3) * FMath::Sin(Index * 0.7 + Ring.Age * 22.0);
			const double Tall = (18.0 + 62.0 * Wave) * Fade;
			Push(FTransform(Turn, Location + FVector(0.0, 0.0, Tall * 0.5) - Out * 16.0, FVector(6.0 * Fade, Length * 0.55, Tall) / 100.0), Second, 1.4f);
		}
	}
	for (int32 Index = Used; Index < LastDrawn; ++Index) { Transforms[Index] = Hidden; }
	const int32 Changed = FMath::Max(Used, LastDrawn);
	LastDrawn = Used;
	if (Changed == 0) { return; }
	Bars->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(Transforms.GetData(), Changed), false, false, true);
	if (Used > 0) { Bars->SetCustomData(0, Used - 1, TConstArrayView<float>(Data.GetData(), Used * Hordespill::ToonCustomDataFloats), false); }
}
