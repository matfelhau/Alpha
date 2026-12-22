#include "ReapManager.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "HordeGameMode.h"
#include "HordeManager.h"
#include "HordeRoster.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "LandskapActor.h"
#include "Materials/MaterialInterface.h"

namespace ReapLook
{
	const FName Ability(TEXT("Reap"));
	const FColor Leaf(0x7D, 0xF0, 0x6A);
	const FColor Bright(0xF4, 0xFF, 0xD8);
	const FColor PetalWhite(0xFF, 0xF6, 0xFA);
	const FColor PetalPink(0xFF, 0x9C, 0xC4);
	const FColor Heart(0xFF, 0xC9, 0x3C);

	constexpr int32 BladeSegments = 40;
	constexpr int32 BladeLayers = 2;
	constexpr int32 PetalsPerFlower = 5;
	constexpr int32 PartsPerFlower = PetalsPerFlower + 1;
	constexpr float BladeHeight = 75.f;
	constexpr float FlowerHeight = 42.f;
	constexpr float HitKick = 0.07f;
	constexpr float KillKick = 0.18f;
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);

	void SetUp(UInstancedStaticMeshComponent* Mesh, const TCHAR* Path, int32 Count)
	{
		if (UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, Path)) { Mesh->SetStaticMesh(Shape); }
		if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath)) { Mesh->SetMaterial(0, Material); }
		TArray<FTransform> Start;
		Start.Init(Hidden, Count);
		Mesh->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
		Mesh->AddInstances(Start, false, false, false);
	}

	void Paint(TArray<float>& Data, const FLinearColor& Color, float Glow)
	{
		Data.Append({ Color.R, Color.G, Color.B, 0.f, Glow });
	}
}

AReapManager::AReapManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	Blade = MakeParts(TEXT("Ljaasveip"));
	Petals = MakeParts(TEXT("Blomster"));
}

UInstancedStaticMeshComponent* AReapManager::MakeParts(const TCHAR* Name)
{
	UInstancedStaticMeshComponent* Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);
	Mesh->bDisableCollision = true;
	Mesh->bReceivesDecals = false;
	Mesh->bAffectDistanceFieldLighting = false;
	Mesh->bAffectDynamicIndirectLighting = false;
	return Mesh;
}

void AReapManager::BeginPlay()
{
	Super::BeginPlay();
	Sim.Reset();
	ReapLook::SetUp(Blade, TEXT("/Engine/BasicShapes/Cube.Cube"), ReapLook::BladeSegments * ReapLook::BladeLayers);
	ReapLook::SetUp(Petals, TEXT("/Engine/BasicShapes/Sphere.Sphere"), Sim.GetSettings().MaxFlowers * ReapLook::PartsPerFlower);
	TArray<float> Data;
	for (int32 Part = 0; Part < ReapLook::BladeSegments * ReapLook::BladeLayers; ++Part)
	{
		const bool bEdge = Part % ReapLook::BladeLayers == 1;
		ReapLook::Paint(Data, FLinearColor(bEdge ? ReapLook::Bright : ReapLook::Leaf), bEdge ? 2.2f : 1.4f);
	}
	Blade->SetCustomData(0, ReapLook::BladeSegments * ReapLook::BladeLayers - 1, TConstArrayView<float>(Data), false);
}

void AReapManager::ResetForRun()
{
	Sim.Reset();
	DrawSwing(FVector::ZeroVector);
	DrawFlowers();
}

void AReapManager::Tick(float DeltaSeconds)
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

	const FReapSettings& Settings = Sim.GetSettings();
	const FVector Body = Ildri->GetActorLocation();
	Sim.AgeFlowers(DeltaSeconds);
	const bool bFighting = Ildri->IsAlive() && !GameMode->IsRunOver() && UHordeSelection::HasAbility(this, ReapLook::Ability);
	if (bFighting)
	{
		FVector Target = FVector::ZeroVector;
		FVector TargetVelocity = FVector::ZeroVector;
		const bool bHasTarget = Horde->FindNearest(Body, Settings.TriggerRange, Target, TargetVelocity);
		const FVector Direction = (Target - Body).GetSafeNormal2D();
		const bool bSwing = Sim.TickTrigger(DeltaSeconds, bHasTarget, FVector2f(FVector2D(Direction)));
		Ildri->SetTimeToCast(bHasTarget ? Sim.GetCooldown() : 100.f);
		if (bSwing) { Ildri->NotifyCast(Direction); }
	}
	if (Sim.Advance(DeltaSeconds) && bFighting)
	{
		bool bHit = false;
		bool bKilled = false;
		Horde->HitInCircle(Body, Settings.Radius, Settings.Damage, Settings.Knockback, Sim.GetStruck(),
			[this](const FVector2f& Offset, float EnemyRadius) { return Sim.HasPassed(Offset, EnemyRadius); },
			[&](const FHordeHit& Hit)
			{
				bHit = true;
				bKilled |= Hit.bKilled;
				if (Hit.bKilled) { Sim.Plant(FVector2f(FVector2D(Hit.Location))); }
			});
		if (bHit) { Ildri->AddCameraKick(bKilled ? ReapLook::KillKick : ReapLook::HitKick); }
	}
	DrawSwing(Body);
	DrawFlowers();
}

void AReapManager::DrawSwing(const FVector& Center)
{
	using namespace ReapLook;
	const bool bShow = Sim.IsVisible();
	if (Blade->GetInstanceCount() == 0 || (!bShow && bBladeHidden)) { return; }
	bBladeHidden = !bShow;

	TArray<FTransform> Parts;
	const float Reached = Sim.GetProgress();
	const float Fade = Sim.GetFade();
	const double Radius = Sim.GetSettings().Radius;
	for (int32 Index = 0; Index < BladeSegments; ++Index)
	{
		const float Along = (Index + 0.5f) / BladeSegments;
		if (!bShow || Along > Reached) { Parts.Add(Hidden); Parts.Add(Hidden); continue; }
		// Bredest rett bak ljaaen, og smalner bakover som en halvmaane.
		const float Behind = Reached > 0.f ? Along / Reached : 0.f;
		const double Width = 95.0 * FMath::Pow(Behind, 1.6f) * Fade;
		const double Angle = Sim.GetStartAngle() + Sim.GetArc() * Along;
		const double Length = Radius * Sim.GetArc() / BladeSegments * 1.15;
		const FQuat Turn(FVector::UpVector, Angle);
		const FVector Out = Turn.GetForwardVector();
		FVector Base = Center;
		Base.Z = Landskap::Height(static_cast<float>(Center.X), static_cast<float>(Center.Y)) + BladeHeight;
		Parts.Add(FTransform(Turn, Base + Out * (Radius - Width * 0.5), FVector(Width, Length, 5.0) / 100.0));
		Parts.Add(FTransform(Turn, Base + Out * Radius + FVector(0.0, 0.0, 4.0), FVector(12.0 * Fade * Behind, Length, 8.0) / 100.0));
	}
	Blade->BatchUpdateInstancesTransforms(0, Parts, false, true, true);
}

void AReapManager::DrawFlowers()
{
	using namespace ReapLook;
	const TArray<FReapFlower>& Flowers = Sim.GetFlowers();
	const int32 Used = Flowers.Num() * PartsPerFlower;
	const int32 Changed = FMath::Min(FMath::Max(Used, LastPetals), Petals->GetInstanceCount());
	LastPetals = Used;
	if (Changed == 0) { return; }
	PetalTransforms.Reset();
	PetalData.Reset();
	for (const FReapFlower& Flower : Flowers)
	{
		// Spretter opp litt for stor og faller paa plass.
		const float Grown = FMath::Clamp(Flower.Age / Sim.GetSettings().FlowerGrowTime, 0.f, 1.f);
		const double Size = (0.85 + 0.35 * Flower.Variation) * (Grown + 0.35 * FMath::Sin(Grown * UE_PI));
		const FVector Base(Flower.Position.X, Flower.Position.Y, Landskap::Height(Flower.Position.X, Flower.Position.Y) + FlowerHeight * Grown);
		const FLinearColor Color = FMath::Lerp(FLinearColor(PetalWhite), FLinearColor(PetalPink), Flower.Variation);
		for (int32 Petal = 0; Petal < PetalsPerFlower; ++Petal)
		{
			const FQuat Turn = FQuat(FVector::UpVector, UE_DOUBLE_TWO_PI * (Petal + Flower.Variation) / PetalsPerFlower) * FQuat(FVector::RightVector, -0.35);
			PetalTransforms.Add(FTransform(Turn, Base + Turn.GetForwardVector() * (19.0 * Size), FVector(34.0, 21.0, 6.0) * Size / 100.0));
			Paint(PetalData, Color, 0.5f);
		}
		PetalTransforms.Add(FTransform(FQuat::Identity, Base + FVector(0.0, 0.0, 5.0 * Size), FVector(15.0, 15.0, 11.0) * Size / 100.0));
		Paint(PetalData, FLinearColor(Heart), 1.f);
	}
	while (PetalTransforms.Num() < Changed) { PetalTransforms.Add(Hidden); }
	Petals->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(PetalTransforms.GetData(), Changed), false, false, true);
	if (Used > 0) { Petals->SetCustomData(0, Used - 1, TConstArrayView<float>(PetalData), false); }
}
