#include "SlashManager.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "ElementEffects.h"
#include "Engine/StaticMesh.h"
#include "HordeGameMode.h"
#include "HordeManager.h"
#include "HordeRoster.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "Materials/MaterialInterface.h"

namespace SlashLook
{
	constexpr int32 Segments = 40;
	constexpr int32 Layers = 2;
	/** Det tunge sveipet gaar paa skraa, saa mye over og under midten. */
	constexpr float HeavyTilt = 45.f;
	constexpr float HitKick = 0.06f;
	constexpr float KillKick = 0.15f;
	constexpr float HeavyKick = 0.1f;
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);

	FLinearColor ColorOf(EHordeElement Element)
	{
		switch (Element)
		{
		case EHordeElement::Sound: return FLinearColor(FColor(0xFF, 0x4F, 0xA8));
		case EHordeElement::Bloom: return FLinearColor(FColor(0x7D, 0xF0, 0x6A));
		default: return FLinearColor(Hordespill::Orange);
		}
	}
}

ASlashManager::ASlashManager()
{
	PrimaryActorTick.bCanEverTick = true;
	Trail = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Lysstripe"));
	SetRootComponent(Trail);
	Trail->SetMobility(EComponentMobility::Movable);
	Trail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Trail->SetGenerateOverlapEvents(false);
	Trail->SetCanEverAffectNavigation(false);
	Trail->SetCastShadow(false);
	Trail->bDisableCollision = true;
	Trail->bReceivesDecals = false;
	Trail->bAffectDistanceFieldLighting = false;
	Trail->bAffectDynamicIndirectLighting = false;
}

void ASlashManager::BeginPlay()
{
	Super::BeginPlay();
	Sim.Reset();
	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))) { Trail->SetStaticMesh(Cube); }
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath)) { Trail->SetMaterial(0, Material); }
	TArray<FTransform> Start;
	Start.Init(SlashLook::Hidden, SlashLook::Segments * SlashLook::Layers);
	Trail->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Trail->ClearInstances();
	Trail->AddInstances(Start, false, false, false);
}

void ASlashManager::ResetForRun()
{
	Sim.Reset();
	Draw(nullptr);
}

bool ASlashManager::GetSettings(const AIldriPawn& Ildri, FSlashSettings& Out) const
{
	if (UHordeSelection::HasAbility(this, TEXT("RadiantArc"))) { Out = SlashNumbers::GetArc(Ildri.GetElement()); }
	else if (UHordeSelection::HasAbility(this, TEXT("Reap"))) { Out = SlashNumbers::GetReap(); }
	else { return false; }
	if (const UHordeSelection* Selection = UHordeSelection::Get(this))
	{
		const FHordeWeaponStats Stats = Selection->GetWeaponStats(Selection->GetSelected().Id);
		Out.Damage *= Stats.Damage;
		Out.Interval /= FMath::Max(Stats.AttackSpeed, 0.01f);
		Out.Radius *= Stats.Area;
	}
	return true;
}

void ASlashManager::Tick(float DeltaSeconds)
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

	const FVector Body = Ildri->GetActorLocation();
	FSlashSettings Settings;
	const bool bFighting = Ildri->IsAlive() && !GameMode->IsRunOver() && GetSettings(*Ildri, Settings);
	if (bFighting)
	{
		FVector Target = FVector::ZeroVector;
		FVector TargetVelocity = FVector::ZeroVector;
		const bool bHasTarget = Horde->FindNearest(Body, Settings.Radius * SlashNumbers::TriggerShare, Target, TargetVelocity);
		const FVector Direction = (Target - Body).GetSafeNormal2D();
		const bool bSwing = Sim.TickTrigger(DeltaSeconds, bHasTarget, FVector2f(FVector2D(Direction)), Settings);
		if (bSwing)
		{
			Color = SlashLook::ColorOf(Ildri->GetElement());
			Ildri->NotifySweep(Direction, Sim.GetStep(), Sim.GetRate());
		}
	}
	if (Sim.Advance(DeltaSeconds) && bFighting)
	{
		bool bHit = false;
		bool bKilled = false;
		// Treffet faller paa samme bilde som i animasjonen.
		const FSlashSettings& Swing = Sim.GetSwing();
		Horde->HitInCircle(Body, Swing.Radius, Swing.Damage, Swing.Knockback, EffectFor(Ildri->GetElement()), Sim.GetStruck(),
			[this](const FVector2f& Offset, float EnemyRadius) { return Sim.IsInArc(Offset, EnemyRadius); },
			[&](const FHordeHit& Hit) { bHit = true; bKilled |= Hit.bKilled; });
		if (bHit) { Ildri->AddCameraKick((bKilled ? SlashLook::KillKick : SlashLook::HitKick) + (Sim.IsHeavy() ? SlashLook::HeavyKick : 0.f)); }
	}
	Draw(Ildri);
}

void ASlashManager::Draw(const AIldriPawn* Ildri)
{
	using namespace SlashLook;
	const bool bShow = Ildri && Sim.IsVisible();
	if (Trail->GetInstanceCount() == 0 || (!bShow && bHidden)) { return; }
	bHidden = !bShow;

	TArray<FTransform> Parts;
	TArray<float> Data;
	const float Reached = Sim.GetProgress();
	const float Fade = Sim.GetFade();
	const double Radius = Sim.GetSwing().Radius;
	const double Widest = Sim.IsHeavy() ? 120.0 : 85.0;
	const FVector Base = Ildri ? FVector(FVector2D(Ildri->GetActorLocation()), Ildri->GetSweepHeight()) : FVector::ZeroVector;
	const FLinearColor Edge = FMath::Lerp(Color, FLinearColor::White, 0.75f);
	for (int32 Index = 0; Index < Segments; ++Index)
	{
		Data.Append({ Color.R, Color.G, Color.B, 0.f, 1.5f, Edge.R, Edge.G, Edge.B, 0.f, 2.3f });
		const float Along = (Index + 0.5f) / Segments;
		if (!bShow || Along > Reached) { Parts.Add(Hidden); Parts.Add(Hidden); continue; }
		// Bredest rett bak haanden, og smalner bakover som en halvmaane.
		const float Behind = Along / Reached;
		const double Width = Widest * FMath::Pow(Behind, 1.6f) * Fade;
		const double Length = Radius * Sim.GetArc() / Segments * 1.15;
		const FQuat Turn(FVector::UpVector, Sim.GetAngle(Along));
		const FVector Out = Turn.GetForwardVector();
		const FVector Lift(0.0, 0.0, Sim.IsHeavy() ? HeavyTilt * (1.f - 2.f * Along) : 0.f);
		Parts.Add(FTransform(Turn, Base + Lift + Out * (Radius - Width * 0.5), FVector(Width, Length, 5.0) / 100.0));
		Parts.Add(FTransform(Turn, Base + Lift + Out * Radius + FVector(0.0, 0.0, 4.0), FVector(12.0 * Fade * Behind, Length, 8.0) / 100.0));
	}
	Trail->BatchUpdateInstancesTransforms(0, Parts, false, false, true);
	Trail->SetCustomData(0, Segments * Layers - 1, TConstArrayView<float>(Data), false);
}
