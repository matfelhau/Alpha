#include "StoryManager.h"

#include "../HordeGameMode.h"
#include "../HordespillTypes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "StorySim.h"

namespace StoryLook
{
	const FColor Under(0x2A, 0x10, 0x26);
	const FColor Thread(0xFF, 0x2E, 0x44);
	const FColor Core(0xFF, 0xD8, 0xDC);
	constexpr int32 RingParts = 48;
	constexpr int32 MaxPlaces = 6;
	/** Ringen med moerk kant, og to deler til traaden eller lyset. */
	constexpr int32 MaxParts = MaxPlaces * (RingParts * 2 + 4);
	constexpr double ThreadLength = 4200.0;
	constexpr double BellHeight = 1500.0;
	/** Saa lenge bruker traaden paa aa sprette opp, og lyset paa aa slukne. */
	constexpr float GoneSeconds = 0.7f;
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
}

AStoryManager::AStoryManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Historiemerker"));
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
	Mesh->bVisibleInRayTracing = false;
}

void AStoryManager::BeginPlay()
{
	Super::BeginPlay();
	if (UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))) { Mesh->SetStaticMesh(Shape); }
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath)) { Mesh->SetMaterial(0, Material); }
	Transforms.Init(StoryLook::Hidden, StoryLook::MaxParts);
	Data.Init(0.f, StoryLook::MaxParts * Hordespill::ToonCustomDataFloats);
	Mesh->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Mesh->AddInstances(Transforms, false, false, false);
}

void AStoryManager::ResetForRun()
{
	Gone.Reset();
	Used = 0;
	Flush();
}

void AStoryManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const FStorySim* Story = GameMode ? GameMode->GetStory() : nullptr;
	if (!Story && LastUsed == 0) { return; }
	Clock = FMath::Fmod(Clock + DeltaSeconds, 60.f);
	Used = 0;
	if (Story)
	{
		const TArray<FStoryPlace>& Places = Story->GetPlaces();
		const FStoryRun& Run = *Story->GetRun();
		Gone.SetNumZeroed(Places.Num());
		for (int32 Index = 0; Index < Places.Num(); ++Index)
		{
			const FStoryPlace& Place = Places[Index];
			if (Place.bDone) { Gone[Index] += DeltaSeconds; }
			const float Left = 1.f - FMath::Clamp(Gone[Index] / StoryLook::GoneSeconds, 0.f, 1.f);
			if (!Place.bShown || Left <= 0.f) { continue; }
			if (!Place.bDone) { DrawRing(Place.Position, Run.Radius, Place.Held, Story->IsInRing() && Story->GetNextPlace() == Index); }
			if (Run.Kind == EStoryGoal::Cut) { DrawThread(Place.Position, 1.f - Left); }
			else { DrawBell(Place.Position, Left); }
		}
	}
	Flush();
}

void AStoryManager::DrawRing(const FVector2f& Center, float Radius, float Held, bool bInside)
{
	const double Length = UE_DOUBLE_TWO_PI * Radius / StoryLook::RingParts;
	const float Pulse = 0.5f + 0.5f * FMath::Sin(Clock * (bInside ? 9.f : 3.f));
	for (int32 Index = 0; Index < StoryLook::RingParts; ++Index)
	{
		// Fylles med klokka fra toppen av skjermen.
		const double Angle = UE_DOUBLE_TWO_PI * Index / StoryLook::RingParts;
		const bool bFilled = Held * StoryLook::RingParts > static_cast<float>(Index);
		const FQuat Turn(FVector::UpVector, Angle);
		const FVector Place(Center.X + FMath::Cos(Angle) * Radius, Center.Y + FMath::Sin(Angle) * Radius, 0.0);
		const double Width = bFilled ? 26.0 : 12.0;
		Push(Place + FVector(0.0, 0.0, 18.0), FVector(Width + 16.0, Length + 4.0, 16.0), Turn, FLinearColor(StoryLook::Under), 0.f);
		Push(Place + FVector(0.0, 0.0, 29.0), FVector(Width, Length * (bFilled ? 1.02 : 0.6), 14.0), Turn, FLinearColor(bFilled ? Hordespill::Gold : Hordespill::Cream), bFilled ? 2.f + Pulse : 0.5f + 0.5f * Pulse);
	}
}

void AStoryManager::DrawThread(const FVector2f& Foot, float Up)
{
	// Innover i bildet og opp, saa den alltid gaar ut av skjermen.
	const FVector Way = FVector(0.55, 0.3, 0.78).GetSafeNormal();
	const double Start = StoryLook::ThreadLength * Up;
	const double Length = StoryLook::ThreadLength - Start;
	const FVector Middle = FVector(Foot.X, Foot.Y, 20.0) + Way * (Start + Length * 0.5);
	const FQuat Turn = FRotationMatrix::MakeFromX(Way).ToQuat();
	const double Width = 15.0 + 3.0 * FMath::Sin(Clock * 5.f);
	Push(Middle, FVector(Length, Width, Width), Turn, FLinearColor(StoryLook::Thread), 3.f);
	// En lys kjerne nederst, der den er festet.
	if (Up <= 0.f) { Push(FVector(Foot.X, Foot.Y, 20.0) + Way * 60.0, FVector(120.0, Width + 5.0, Width + 5.0), Turn, FLinearColor(StoryLook::Core), 3.f); }
}

void AStoryManager::DrawBell(const FVector2f& Place, float Fade)
{
	// Slag i takt med klokken: bredt naar den ringer, og saa smalere.
	const double Ring = FMath::Exp(-3.f * FMath::Frac(Clock / 1.5f));
	const double Width = (10.0 + 26.0 * Ring) * Fade;
	Push(FVector(Place.X, Place.Y, StoryLook::BellHeight * 0.5), FVector(Width, Width, StoryLook::BellHeight), FQuat(FVector::UpVector, UE_DOUBLE_PI * 0.25), FLinearColor(Hordespill::Yellow), 2.5f);
}

void AStoryManager::Push(const FVector& Location, const FVector& Size, const FQuat& Rotation, const FLinearColor& Color, float Glow)
{
	if (Used >= Transforms.Num()) { return; }
	// Kuben er 100 cm.
	Transforms[Used] = FTransform(Rotation, Location, Size / 100.0);
	float* Values = &Data[Used * Hordespill::ToonCustomDataFloats];
	Values[0] = Color.R;
	Values[1] = Color.G;
	Values[2] = Color.B;
	Values[3] = 0.f;
	Values[4] = Glow;
	++Used;
}

void AStoryManager::Flush()
{
	if (Used == 0 && LastUsed == 0) { return; }
	for (int32 Index = Used; Index < LastUsed; ++Index) { Transforms[Index] = StoryLook::Hidden; }
	const int32 Changed = FMath::Max(Used, LastUsed);
	LastUsed = Used;
	Mesh->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(Transforms.GetData(), Changed), false, false, true);
	if (Used > 0) { Mesh->SetCustomData(0, Used - 1, TConstArrayView<float>(Data.GetData(), Used * Hordespill::ToonCustomDataFloats), false); }
}
