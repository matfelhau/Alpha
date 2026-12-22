#include "ChestManager.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Fiender/EnemyText.h"
#include "HAL/PlatformTime.h"
#include "HordeGameMode.h"
#include "Materials/MaterialInterface.h"
#include "Meny/MenyActor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PickupManager.h"
#include "Upgrades/HordeUpgrades.h"

DEFINE_LOG_CATEGORY_STATIC(LogChest, Log, All);

namespace ChestLook
{
	const FColor Wood(0x3A, 0x2A, 0x5C);
	const FColor WoodDark(0x24, 0x1A, 0x3C);
	const FColor Gold(0xEB, 0xAD, 0x4A);
	const FColor Light(0xFF, 0xDC, 0x7A);
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
	const TCHAR* const Shapes[] = { TEXT("/Engine/BasicShapes/Cube.Cube"), TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), TEXT("/Engine/BasicShapes/Cone.Cone") };
}

AChestManager::AChestManager()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	for (const TCHAR* const Name : { TEXT("KisteKuber"), TEXT("KisteSylindre"), TEXT("KisteKjegler") })
	{
		UInstancedStaticMeshComponent* Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->bDisableCollision = true;
		Mesh->bReceivesDecals = false;
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->bAffectDynamicIndirectLighting = false;
		Mesh->bVisibleInRayTracing = false;
		Meshes.Add(Mesh);
	}
}

void AChestManager::BeginPlay()
{
	Super::BeginPlay();
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath);
	for (int32 Shape = 0; Shape < NumShapes; ++Shape)
	{
		UInstancedStaticMeshComponent* Mesh = Meshes[Shape];
		if (UStaticMesh* Model = LoadObject<UStaticMesh>(nullptr, ChestLook::Shapes[Shape])) { Mesh->SetStaticMesh(Model); }
		if (Material) { Mesh->SetMaterial(0, Material); }
		Mesh->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	}
	MakeRoom(1);
	RunSeed = static_cast<int32>(FPlatformTime::Cycles() & 0x7fffffff);
	ResetForRun();
}

void AChestManager::MakeRoom(int32 Chests)
{
	const int32 Wanted = ChestRules::GetDrawRoom(Room, Chests);
	if (Wanted == Room) { return; }
	TArray<FTransform> Added;
	Added.Init(ChestLook::Hidden, (Wanted - Room) * PerChest);
	for (int32 Shape = 0; Shape < NumShapes; ++Shape)
	{
		Places[Shape].Append(Added);
		Data[Shape].SetNumZeroed(Places[Shape].Num() * Hordespill::ToonCustomDataFloats);
		Meshes[Shape]->AddInstances(Added, false, false, false);
	}
	Room = Wanted;
}

void AChestManager::ResetForRun()
{
	Sim.Reset(++RunSeed);
	// -HordeKiste: en kiste ved starten, til proeving og bilder.
	if (FParse::Param(FCommandLine::Get(), TEXT("HordeKiste"))) { Sim.Drop(FVector2f(420.f, 0.f), EHordeKind::Bellwether); }
}

void AChestManager::Update(float DeltaSeconds, const FVector2f& Player, bool bCanOpen, const AHordeGameMode& GameMode)
{
	Clock = FMath::Fmod(Clock + DeltaSeconds, 60.f);
	Sim.Step(DeltaSeconds);
	const AMenyActor* Menu = GameMode.GetMenu();
	// Kom det et nytt nivaa i samme bilde, venter kisten til kortene er valgt.
	if (bCanOpen && (!Menu || Menu->GetFlow().GetSide() == EMenyside::Playing))
	{
		int32 Count = 0;
		FHordeChest Opened;
		if (Sim.TryOpen(Player, Count, Opened)) { Open(Count, Opened, GameMode); }
	}
	Draw();
}

void AChestManager::Open(int32 Count, const FHordeChest& Chest, const AHordeGameMode& GameMode)
{
	UHordeUpgrades* Upgrades = GameMode.GetUpgrades();
	if (!Upgrades) { return; }
	const TArray<FMenyKort> Cards = Upgrades->GrantRandom(Count, ChestRules::GetFourStars(Chest.Round), ChestRules::GetFiveStars(Chest.Round));
	if (AHordeGameMode* Mode = AHordeGameMode::Get(this)) { Mode->GetCounter().AddChest(); }
	UE_LOG(LogChest, Display, TEXT("KISTE powerups=%d tid=%.1f"), Cards.Num(), GameMode.GetRunTime());
	// Foelger med kisten. Krystallene flyr naar kortene er lukket.
	if (APickupManager* Pickups = GameMode.GetPickups()) { Pickups->PullAll(); }
	if (AMenyActor* Menu = GameMode.GetMenu()) { Menu->ShowChest(Cards, EnemyText::GetName(Chest.Boss)); }
}

void AChestManager::Part(int32 Shape, const FVector& Location, const FVector& Diameter, const FQuat& Rotation, const FColor& Color, float Glow)
{
	int32& Next = Used[Shape];
	if (Next >= Places[Shape].Num()) { return; }
	// Grunnformene er 100 cm.
	Places[Shape][Next] = FTransform(Rotation, Location, Diameter / 100.0);
	const FLinearColor Linear(Color);
	float* Values = &Data[Shape][Next * Hordespill::ToonCustomDataFloats];
	Values[0] = Linear.R;
	Values[1] = Linear.G;
	Values[2] = Linear.B;
	Values[3] = 0.f;
	Values[4] = Glow;
	++Next;
}

void AChestManager::DrawChest(const FHordeChest& Chest)
{
	using namespace ChestLook;
	// Faller ned, og klemmes litt sammen idet den lander.
	const double Fall = FMath::Clamp(static_cast<double>(Chest.Age / ChestRules::LandTime), 0.0, 1.0);
	const double Since = static_cast<double>(Chest.Age - ChestRules::LandTime);
	const double Squash = Since >= 0.0 ? 0.18 * FMath::Exp(-9.0 * Since) * FMath::Cos(22.0 * Since) : 0.0;
	const FVector Stretch(1.0 + Squash * 0.6, 1.0 + Squash * 0.6, 1.0 - Squash);
	const FVector Base(Chest.Position.X, Chest.Position.Y, 700.0 * (1.0 - Fall * Fall));
	auto Add = [&](int32 Shape, const FVector& Place, const FVector& Diameter, const FQuat& Rotation, const FColor& Color, float Glow = 0.f)
	{
		Part(Shape, Base + Place * Stretch, Diameter * Stretch, Rotation, Color, Glow);
	};
	const FQuat Flat = FQuat::Identity;
	// Sylinderen ligger langs Y. Forsiden er mot kameraet, altsaa mot -X.
	const FQuat Lying(FVector::ForwardVector, UE_DOUBLE_HALF_PI);
	Add(0, FVector(0.0, 0.0, 42.0), FVector(100.0, 160.0, 76.0), Flat, Wood);
	Add(1, FVector(0.0, 0.0, 80.0), FVector(98.0, 98.0, 156.0), Lying, WoodDark);
	Add(0, FVector(0.0, 0.0, 80.0), FVector(108.0, 168.0, 12.0), Flat, Gold);
	Add(0, FVector(0.0, 0.0, 8.0), FVector(108.0, 168.0, 14.0), Flat, Gold);
	for (const double Side : { -1.0, 1.0 })
	{
		Add(0, FVector(0.0, 62.0 * Side, 42.0), FVector(106.0, 18.0, 78.0), Flat, Gold);
		Add(1, FVector(0.0, 62.0 * Side, 80.0), FVector(108.0, 108.0, 18.0), Lying, Gold);
	}
	Add(0, FVector(-56.0, 0.0, 76.0), FVector(14.0, 34.0, 34.0), FQuat(FVector::ForwardVector, UE_DOUBLE_PI / 4.0), Light, 1.2f + 0.6f * FMath::Sin(Clock * 4.f));
	if (Since < 0.0) { return; }

	// En lysende spiss som peker ned paa kisten, saa den synes over horden.
	const FVector Ground(Chest.Position.X, Chest.Position.Y, 0.0);
	const double Bob = 14.0 * FMath::Sin(Clock * 3.0);
	const FQuat Spin(FVector::UpVector, Clock * 1.5);
	Part(2, Ground + FVector(0.0, 0.0, 275.0 + Bob), FVector(54.0, 54.0, 60.0), Spin * FQuat(FVector::ForwardVector, UE_DOUBLE_PI), Light, 1.8f);
	Part(2, Ground + FVector(0.0, 0.0, 325.0 + Bob), FVector(54.0, 54.0, 40.0), Spin, Light, 1.8f);
	for (int32 Index = 0; Index < 8; ++Index)
	{
		// Der spilleren maa staa.
		const double Angle = UE_DOUBLE_TWO_PI * Index / 8.0 + Clock * 0.6;
		Part(0, Ground + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * ChestRules::OpenDistance + FVector(0.0, 0.0, 14.0), FVector(14.0, 62.0, 12.0), FQuat(FVector::UpVector, Angle), Light, 1.5f);
	}
}

void AChestManager::Draw()
{
	const int32 Count = Sim.GetChests().Num();
	if (Count == 0 && !bWasDrawn) { return; }
	MakeRoom(Count);
	for (int32 Shape = 0; Shape < NumShapes; ++Shape)
	{
		Used[Shape] = 0;
		for (FTransform& Place : Places[Shape]) { Place = ChestLook::Hidden; }
	}
	for (const FHordeChest& Chest : Sim.GetChests()) { DrawChest(Chest); }
	for (int32 Shape = 0; Shape < NumShapes; ++Shape)
	{
		Meshes[Shape]->BatchUpdateInstancesTransforms(0, Places[Shape], false, false, true);
		if (Used[Shape] > 0) { Meshes[Shape]->SetCustomData(0, Used[Shape] - 1, TConstArrayView<float>(Data[Shape].GetData(), Used[Shape] * Hordespill::ToonCustomDataFloats), false); }
	}
	bWasDrawn = Count > 0;
}
