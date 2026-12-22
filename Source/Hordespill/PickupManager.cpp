#include "PickupManager.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "HordeGameMode.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "Materials/MaterialInterface.h"
#include "Meny/Lag/RundeLagSystem.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace PickupLook
{
	/** Blaatt og fiolett brukes ikke av ild, gulv eller fiender, saa EXP er lett aa finne. */
	struct FPickupLook { FColor Small, Large; float Glow; float Size; };
	const FPickupLook PickupLooks[static_cast<int32>(EPickupType::Count)] = {
		{ FColor(0x36, 0x7E, 0xFF), FColor(0xB0, 0x68, 0xFF), 1.0f, 36.f }, // Exp
		{ FColor(0xE8, 0x2F, 0x4A), FColor(0xE8, 0x2F, 0x4A), 1.6f, 74.f }, // Lodestone
	};

	constexpr int32 PartsPerItem = 2;
	constexpr int32 MaxDrawn = FPickupSim::MaxItems + 100;
	constexpr int32 RingParts = 32;
	constexpr float RingTime = 0.7f;
	/** Fra den siste krystallen fra PullAll er framme, og til kortene kommer. */
	constexpr float CountTime = 0.8f;
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
}

APickupManager::APickupManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	auto Make = [this](const TCHAR* Name)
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
		Mesh->bAffectDynamicIndirectLighting = false;
		Mesh->bAffectDistanceFieldLighting = false;
		return Mesh;
	};
	Crystals = Make(TEXT("Krystaller"));
	Ring = Make(TEXT("Ring"));
}

void APickupManager::SetUp(UInstancedStaticMeshComponent* Mesh, const TCHAR* MeshPath, int32 Count)
{
	if (UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, MeshPath)) { Mesh->SetStaticMesh(Shape); }
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath)) { Mesh->SetMaterial(0, Material); }
	Mesh->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	TArray<FTransform> Start;
	Start.Init(PickupLook::Hidden, Count);
	Mesh->AddInstances(Start, false, false, false);
}

void APickupManager::BeginPlay()
{
	Super::BeginPlay();
	SetUp(Crystals, TEXT("/Engine/BasicShapes/Cone.Cone"), PickupLook::MaxDrawn * PickupLook::PartsPerItem);
	SetUp(Ring, TEXT("/Engine/BasicShapes/Sphere.Sphere"), PickupLook::RingParts);
	const FLinearColor Gold(Hordespill::Yellow);
	const float Data[Hordespill::ToonCustomDataFloats] = { Gold.R, Gold.G, Gold.B, 0.f, 2.f };
	for (int32 Index = 0; Index < PickupLook::RingParts; ++Index) { Ring->SetCustomData(Index, MakeArrayView(Data)); }
	FParse::Value(FCommandLine::Get(), TEXT("HordeExp="), FixedCount);
	FParse::Value(FCommandLine::Get(), TEXT("HordeDrag="), PullAt);
	FParse::Value(FCommandLine::Get(), TEXT("HordeLodestone="), LodestoneAt);
	Lodestones = FLodestoneDrop(FMath::Rand());
	if (LodestoneAt >= 0.f) { Lodestones.SetWait(LodestoneAt); }
	FixedCount = FMath::Clamp(FixedCount, 0, FPickupSim::MaxItems);
}

void APickupManager::ResetForRun()
{
	Sim.Reset();
	Lodestones.Reset();
	if (LodestoneAt >= 0.f) { Lodestones.SetWait(LodestoneAt); }
	Progress.Reset();
	WaitingLevels = 0;
	LevelWait = 0.f;
	bPulling = false;
	LevelUpAge = 1000.f;
	Draw();
	DrawLevelUp();
}

void APickupManager::Drop(EPickupType Type, const FVector& Location, int32 Value)
{
	Sim.Drop(Type, FVector2f(FVector2D(Location)), Value);
}

void APickupManager::DropSplit(EPickupType Type, const FVector& Location, int32 Value, float Spread)
{
	Sim.DropSplit(Type, FVector2f(FVector2D(Location)), Value, Spread);
}

void APickupManager::OfferLodestone(const FVector& Location)
{
	if (Lodestones.TryDrop()) { Drop(EPickupType::Lodestone, Location); }
}

bool APickupManager::GetLodestone(FVector2f& OutPlace) const
{
	if (!Lodestones.IsOnGround()) { return false; }
	const FPickup* Item = Sim.GetItems().FindByPredicate([](const FPickup& Each) { return Each.Type == EPickupType::Lodestone; });
	if (Item) { OutPlace = Item->Position; }
	return Item != nullptr;
}

void APickupManager::PullAll()
{
	const int32 Pieces = Sim.PullAll();
	UE_LOG(LogTemp, Display, TEXT("EXP suges inn, biter=%d"), Pieces);
}

void APickupManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	if (!Ildri) { return; }
	if (!bLinked)
	{
		bLinked = true;
		AddTickPrerequisiteActor(Ildri);
	}
	while (Sim.Num() < FixedCount)
	{
		const float Limit = Hordespill::ArenaHalfSize - 100.f;
		Sim.Drop(EPickupType::Exp, FVector2f(FMath::FRandRange(-Limit, Limit), FMath::FRandRange(-Limit, Limit)), 1);
	}

	Clock = FMath::Fmod(Clock + DeltaSeconds, 1000.f);
	LevelUpAge += DeltaSeconds;
	if (PullAt >= 0.f && GameMode->GetRunTime() >= PullAt)
	{
		PullAt = -1.f;
		PullAll();
	}
	Lodestones.Step(DeltaSeconds);
	Collected.Reset();
	Sim.Step(DeltaSeconds, FVector2f(FVector2D(Ildri->GetActorLocation())), Ildri->IsAlive() && !GameMode->IsRunOver(), Collected, GameMode->GetFactors().PickupRadius);
	int32 Exp = 0;
	bool bTookLodestone = false;
	bPulling = Sim.IsPullingAll();
	for (const FPickup& Item : Collected)
	{
		bPulling |= Item.bCalled;
		if (Item.Type == EPickupType::Exp) { Exp += Item.Value; }
		bTookLodestone |= Item.Type == EPickupType::Lodestone;
	}
	if (bTookLodestone)
	{
		Lodestones.NotifyTaken();
		PullAll();
		bPulling |= Sim.IsPullingAll();
		Ildri->AddCameraKick(0.25f);
		if (URundeLagSystem* Layers = URundeLagSystem::Get(this)) { Layers->NotifyPickup(EPlukk::Lodestone, 0); }
	}
	const int32 Levels = Exp > 0 ? Progress.Add(Exp) : 0;
	if (Levels > 0)
	{
		LevelUpAge = 0.f;
		WaitingLevels += Levels;
		UE_LOG(LogTemp, Display, TEXT("NIVAA %d"), Progress.GetLevel());
	}
	Draw();
	DrawLevelUp();
	// Til slutt, for kortene stopper runden. Suges alt inn, skal tallet telles ferdig foerst.
	LevelWait = bPulling ? PickupLook::CountTime : FMath::Max(0.f, LevelWait - DeltaSeconds);
	if (WaitingLevels > 0 && LevelWait <= 0.f)
	{
		const int32 Ready = WaitingLevels;
		WaitingLevels = 0;
		Ildri->AddCameraKick(0.35f);
		GameMode->NotifyLevelsGained(Ready);
	}
}

void APickupManager::Draw()
{
	using namespace PickupLook;
	const TArray<FPickup>& Items = Sim.GetItems();
	const int32 Count = FMath::Min(Items.Num(), MaxDrawn);
	const int32 Touched = FMath::Max(Count, LastDrawn);
	LastDrawn = Count;
	if (Touched == 0 || !Crystals->GetStaticMesh()) { return; }

	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	const FVector2f Player = Ildri ? FVector2f(FVector2D(Ildri->GetActorLocation())) : FVector2f(0.f, 0.f);
	CrystalTransforms.SetNumUninitialized(Touched * PartsPerItem, EAllowShrinking::No);
	CrystalData.SetNumUninitialized(Touched * PartsPerItem * Hordespill::ToonCustomDataFloats, EAllowShrinking::No);
	for (int32 Index = 0; Index < Touched; ++Index)
	{
		FTransform* Pair = &CrystalTransforms[Index * PartsPerItem];
		float* Data = &CrystalData[Index * PartsPerItem * Hordespill::ToonCustomDataFloats];
		if (Index >= Count)
		{
			Pair[0] = Pair[1] = Hidden;
			FMemory::Memzero(Data, sizeof(float) * PartsPerItem * Hordespill::ToonCustomDataFloats);
			continue;
		}
		const FPickup& Item = Items[Index];
		const FPickupLook& Look = PickupLooks[static_cast<int32>(Item.Type)];
		const float Rich = FMath::Clamp((Item.Value - 1) / 9.f, 0.f, 1.f);
		const float Hop = FMath::Clamp(Item.Age / FPickupSim::HopTime, 0.f, 1.f);
		const float Size = Look.Size * (1.f + 0.6f * Rich) * (0.4f + 0.6f * Hop);
		// Alder i stedet for indeks gir egen rytme, ogsaa naar plassen i lista endres.
		const float Height = Size * 1.1f + 70.f * 4.f * Hop * (1.f - Hop) + 5.f * FMath::Sin(Item.Age * 3.f) + (Item.PullTime > 0.f ? FMath::Min(35.f, Item.PullTime * 200.f) : 0.f);
		const FQuat Spin(FVector::UpVector, static_cast<double>(Item.Age) * 2.2);
		const FVector Center(Item.Position.X, Item.Position.Y, Height);
		const FVector Scale(Size * 0.0075, Size * 0.0075, Size * 0.0105);
		Pair[0] = FTransform(Spin, Center + FVector(0.0, 0.0, Size * 0.52), Scale);
		Pair[1] = FTransform(Spin * FQuat(FVector::ForwardVector, UE_DOUBLE_PI), Center - FVector(0.0, 0.0, Size * 0.52), Scale);
		if (Item.bCalled && Item.PullTime > 0.f)
		{
			// Nedre halvdel blir en tynn hale, saa krystallene leses som en stroem.
			const FVector Away = FVector(Item.Position.X - Player.X, Item.Position.Y - Player.Y, 0.0).GetSafeNormal();
			const double Tail = FMath::Min(260.0, 40.0 + 320.0 * Item.PullTime);
			Pair[1] = FTransform(FQuat::FindBetweenNormals(FVector::UpVector, Away), Center + Away * Tail * 0.5, FVector(Size * 0.0042, Size * 0.0042, Tail * 0.01));
		}

		const FLinearColor Color = FMath::Lerp(FLinearColor(Look.Small), FLinearColor(Look.Large), Rich);
		for (int32 Part = 0; Part < PartsPerItem; ++Part)
		{
			// Oevre halvdel lysere, saa formen leses ovenfra.
			const FLinearColor Shade = Part == 0 ? FMath::Lerp(Color, FLinearColor::White, Item.Type == EPickupType::Lodestone ? 0.9f : 0.16f) : Color;
			*Data++ = Shade.R;
			*Data++ = Shade.G;
			*Data++ = Shade.B;
			*Data++ = 0.f;
			*Data++ = Look.Glow;
		}
	}
	Crystals->SetCustomData(0, Touched * PartsPerItem - 1, TConstArrayView<float>(CrystalData), false);
	Crystals->BatchUpdateInstancesTransforms(0, CrystalTransforms, false, true, true);
}

void APickupManager::DrawLevelUp()
{
	using namespace PickupLook;
	const bool bShow = LevelUpAge < RingTime;
	if (!bShow && bRingHidden) { return; }
	bRingHidden = !bShow;

	TArray<FTransform, TInlineAllocator<RingParts>> Parts;
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	const float T = LevelUpAge / RingTime;
	for (int32 Index = 0; Index < RingParts; ++Index)
	{
		if (!bShow || !Ildri) { Parts.Add(Hidden); continue; }
		const FQuat Turn(FVector::UpVector, UE_DOUBLE_TWO_PI * Index / RingParts);
		const double Radius = 60.0 + 380.0 * (1.0 - FMath::Square(1.0 - T));
		FVector Location = Ildri->GetActorLocation() + Turn.RotateVector(FVector(Radius, 0.0, 0.0));
		Location.Z = 14.0 + (Index % 2) * 120.0 * T * (1.0 - T);
		const double Size = (1.0 - T) * (Index % 2 ? 0.40 : 0.60);
		Parts.Add(FTransform(Turn, Location, FVector(Size * 0.6, Size * 1.6, Size * 0.6)));
	}
	Ring->BatchUpdateInstancesTransforms(0, TArray<FTransform>(Parts), false, true, true);
}
