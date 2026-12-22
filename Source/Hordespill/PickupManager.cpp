#include "PickupManager.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Evner/EffektMesh.h"
#include "HordeGameMode.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Meny/Lag/RundeLagSystem.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "StaticMeshAttributes.h"

namespace PickupLook
{
	const FColor LodestoneRed(0xE8, 0x2F, 0x4A);
	constexpr float LodestoneGlow = 1.6f;
	constexpr float LodestoneSize = 74.f;

	/** Er det flere av de store enn dette, tegnes resten som formen under. De smaa har alltid plass. */
	constexpr int32 MaxCrystals[KrystallForm::NumTiers] = { FPickupSim::MaxItems + 100, 800, 400 };
	constexpr int32 MaxCones = FPickupSim::MaxItems + 100;
	/** Saa mye at flatene faar rene farger og ingen ekstra strek fra PP_Toon. */
	constexpr float CrystalGlow = 0.5f;
	/** Luft under spissen, i cm. */
	constexpr float Clearance = 7.f;
	constexpr int32 RingParts = 32;
	constexpr float RingTime = 0.7f;
	/** Fra den siste krystallen fra PullAll er framme, og til kortene kommer. */
	constexpr float CountTime = 0.8f;
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);

	/** Hopper ut av fienden, og loeftes naar den flyr mot spilleren. */
	float GetHop(const FPickup& Item) { return FMath::Clamp(Item.Age / FPickupSim::HopTime, 0.f, 1.f); }
	float GetLift(const FPickup& Item)
	{
		const float Hop = GetHop(Item);
		return 70.f * 4.f * Hop * (1.f - Hop) + 5.f * FMath::Sin(Item.Age * 3.f) + (Item.PullTime > 0.f ? FMath::Min(35.f, Item.PullTime * 200.f) : 0.f);
	}

	/** Bygger formen en gang. Del 0 har fargene i punktene, og del 1 er streken. */
	UStaticMesh* MakeCrystal(UObject& Owner, KrystallForm::ETier Tier)
	{
		const KrystallForm::FShape Shape = KrystallForm::Make(Tier);
		FMeshDescription Description;
		FStaticMeshAttributes Attributes(Description);
		Attributes.Register();
		TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
		TVertexInstanceAttributesRef<FVector3f> Tangents = Attributes.GetVertexInstanceTangents();
		TVertexInstanceAttributesRef<float> Signs = Attributes.GetVertexInstanceBinormalSigns();
		TVertexInstanceAttributesRef<FVector4f> Colors = Attributes.GetVertexInstanceColors();
		TPolygonGroupAttributesRef<FName> Slots = Attributes.GetPolygonGroupMaterialSlotNames();
		UStaticMesh* Mesh = NewObject<UStaticMesh>(&Owner);
		auto AddPart = [&](const TCHAR* Slot, const TCHAR* MaterialPath, const TArray<KrystallForm::FFace>& Faces)
		{
			const FName SlotName(Slot);
			Mesh->GetStaticMaterials().Add(FStaticMaterial(LoadObject<UMaterialInterface>(nullptr, MaterialPath), SlotName, SlotName));
			const FPolygonGroupID Group = Description.CreatePolygonGroup();
			Slots[Group] = SlotName;
			for (const KrystallForm::FFace& Face : Faces)
			{
				// Meshen gjoer om fra lineaert til sRGB, saa fargen maa gaa den andre veien foerst.
				const FLinearColor Color(FEffektMesh::Paint(KrystallForm::GetColor(Tier, Face.Tone)));
				TArray<FVertexInstanceID, TInlineAllocator<3>> Corners;
				for (const FVector& Corner : Face.Corners)
				{
					const FVertexID Vertex = Description.CreateVertex();
					Positions[Vertex] = FVector3f(Corner);
					const FVertexInstanceID Instance = Description.CreateVertexInstance(Vertex);
					// Samme retning overalt, saa PP_Toon ikke tegner strek mellom flatene.
					Normals[Instance] = FVector3f(0.f, 0.f, 1.f);
					Tangents[Instance] = FVector3f(1.f, 0.f, 0.f);
					Signs[Instance] = 1.f;
					Colors[Instance] = FVector4f(Color.R, Color.G, Color.B, Color.A);
					Corners.Add(Instance);
				}
				Description.CreateTriangle(Group, Corners);
			}
		};
		AddPart(TEXT("Flater"), TEXT("/Game/Materialer/M_ToonVertex.M_ToonVertex"), Shape.Faces);
		// Dette materialet vises bare fra forsiden. Streken er vrengt, saa bare kanten av den synes.
		AddPart(TEXT("Strek"), Hordespill::ToonInstancedMaterialPath, Shape.Line);
		UStaticMesh::FBuildMeshDescriptionsParams Params;
		Params.bFastBuild = true;
		Params.bMarkPackageDirty = false;
		Params.bBuildSimpleCollision = false;
		Params.bCommitMeshDescription = false;
		Mesh->BuildFromMeshDescriptions({ &Description }, Params);
		return Mesh;
	}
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
	const TCHAR* const Names[] = { TEXT("SmaaKrystaller"), TEXT("Krystaller"), TEXT("Klynger") };
	static_assert(UE_ARRAY_COUNT(Names) == KrystallForm::NumTiers);
	for (int32 Tier = 0; Tier < KrystallForm::NumTiers; ++Tier) { CrystalMeshes.Add(FInstancePool::Make(*this, Names[Tier])); }
	ConeMesh = FInstancePool::Make(*this, TEXT("Haler"));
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
	// -HordeUtenExpSkygge tegner krystallene uten skygge, til maaling.
	const bool bShadow = !FParse::Param(FCommandLine::Get(), TEXT("HordeUtenExpSkygge"));
	for (int32 Tier = 0; Tier < KrystallForm::NumTiers; ++Tier)
	{
		CrystalMeshes[Tier]->SetStaticMesh(PickupLook::MakeCrystal(*this, static_cast<KrystallForm::ETier>(Tier)));
		CrystalMeshes[Tier]->SetCastShadow(bShadow);
		Crystals[Tier].SetUp(CrystalMeshes[Tier], PickupLook::MaxCrystals[Tier]);
	}
	Cones.SetUp(ConeMesh, TEXT("/Engine/BasicShapes/Cone.Cone"), PickupLook::MaxCones);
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
		Sim.Drop(EPickupType::Exp, FVector2f(FMath::FRandRange(-Limit, Limit), FMath::FRandRange(-Limit, Limit)), Sim.Num() % 30 == 0 ? KrystallForm::LargeFrom : Sim.Num() % 8 == 0 ? KrystallForm::MediumFrom : 1);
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
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	const FVector2f Player = Ildri ? FVector2f(FVector2D(Ildri->GetActorLocation())) : FVector2f(0.f, 0.f);
	for (FInstancePool& Pool : Crystals) { Pool.Begin(); }
	Cones.Begin();
	for (const FPickup& Item : Sim.GetItems())
	{
		if (Item.Type == EPickupType::Exp) { DrawExp(Item, Player); }
		else { DrawLodestone(Item); }
	}
	for (FInstancePool& Pool : Crystals) { Pool.Flush(); }
	Cones.Flush();
}

void APickupManager::DrawExp(const FPickup& Item, const FVector2f& Player)
{
	using namespace PickupLook;
	int32 Tier = static_cast<int32>(KrystallForm::GetTier(Item.Value));
	while (Tier > 0 && Crystals[Tier].IsFull()) { --Tier; }
	const KrystallForm::ETier Shape = static_cast<KrystallForm::ETier>(Tier);
	const double Size = 0.4 + 0.6 * GetHop(Item);
	const FVector Foot(Item.Position.X, Item.Position.Y, Clearance + GetLift(Item));
	// Lyset er malt paa, saa de vugger i stedet for aa snurre. Alderen gir hver av dem egen rytme.
	const FQuat Turn(FVector::UpVector, 0.22 * FMath::Sin(Item.Age * 1.7));
	const FQuat Lean(FVector::ForwardVector, 0.14 * FMath::Sin(Item.Age * 1.1));
	Crystals[Tier].Push(FTransform(Lean * Turn, Foot, FVector(Size)), FLinearColor(KrystallForm::GetColor(Shape, KrystallForm::LineTone)), CrystalGlow);
	if (!Item.bCalled || Item.PullTime <= 0.f) { return; }
	// En tynn hale, saa krystallene leses som en stroem.
	const FVector Away = FVector(Item.Position.X - Player.X, Item.Position.Y - Player.Y, 0.0).GetSafeNormal();
	const double Tail = FMath::Min(260.0, 40.0 + 320.0 * Item.PullTime);
	const FVector Middle = Foot + FVector(0.0, 0.0, 38.0 * Size);
	Cones.Push(Middle + Away * Tail * 0.5, FVector(15.0, 15.0, Tail), FQuat::FindBetweenNormals(FVector::UpVector, Away), FLinearColor(KrystallForm::GetColor(Shape, 2)), 1.f);
}

void APickupManager::DrawLodestone(const FPickup& Item)
{
	using namespace PickupLook;
	const double Size = LodestoneSize * (0.4 + 0.6 * GetHop(Item));
	const FQuat Spin(FVector::UpVector, static_cast<double>(Item.Age) * 2.2);
	const FVector Center(Item.Position.X, Item.Position.Y, Size * 1.1 + GetLift(Item));
	const FVector Diameter(Size * 0.75, Size * 0.75, Size * 1.05);
	const FLinearColor Color(LodestoneRed);
	// Oevre halvdel er lysere, saa formen leses ovenfra.
	Cones.Push(Center + FVector(0.0, 0.0, Size * 0.52), Diameter, Spin, FMath::Lerp(Color, FLinearColor::White, 0.9f), LodestoneGlow);
	Cones.Push(Center - FVector(0.0, 0.0, Size * 0.52), Diameter, Spin * FQuat(FVector::ForwardVector, UE_DOUBLE_PI), Color, LodestoneGlow);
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
