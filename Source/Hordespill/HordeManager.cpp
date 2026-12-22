#include "HordeManager.h"

#include "BossManager.h"
#include "ChestManager.h"
#include "Async/ParallelFor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "EffectManager.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "HordeGameMode.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "Materials/MaterialInterface.h"
#include "Meny/InnstillingLagring.h"
#include "Meny/RundeTreff.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "PickupManager.h"

namespace
{
	// Skala 0 i origo: tegnes ikke, og utvider ikke bounds utenfor arenaen.
	const FTransform HordeHidden(FQuat(0.0, 0.0, 0.0, 1.0), FVector(0.0, 0.0, 0.0), FVector(0.0, 0.0, 0.0));

	const TCHAR* const HordeSphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* const HordeCone = TEXT("/Engine/BasicShapes/Cone.Cone");
	const TCHAR* const HordeCube = TEXT("/Engine/BasicShapes/Cube.Cube");
	/** Det meste DrawPattern bruker: ringen med moerk kant, og vinklene i aapningen. */
	constexpr int32 HordePatternMarks = 96;
	constexpr int32 HordeRingParts = 40;
	constexpr float HordePatternRadius = 430.f;
	/** Tre streker per Lancer og tre kuler per skudd. */
	constexpr int32 HordeMaxWarnings = EnemyKinds::Get(EHordeKind::Lancer).MaxAlive * 3 + HordePatternMarks;
	constexpr int32 HordeMaxShotBalls = FEnemyShotSim::MaxShots * 3;
	constexpr float HordeMaxShotFrame = 0.1f;

	/** Nyansen foelger tegneplassen. */
	float HordeMix(int32 LocalSlot) { return FMath::Frac(LocalSlot * 0.618034f); }

	FVector HordeTo3D(const FVector2f& Value, float Z)
	{
		return FVector(Value.X, Value.Y, Z);
	}
}

AHordeManager::AHordeManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));

	for (int32 Kind = 0; Kind < MonsterLook::NumKinds; ++Kind)
	{
		int32 NumParts = 0;
		const MonsterLook::FPartLook* Looks = MonsterLook::GetParts(static_cast<EHordeKind>(Kind), NumParts);
		for (int32 Part = 0; Part < MonsterLook::MaxParts; ++Part)
		{
			// Bare kroppen kaster skygge, resten synes knapt i den.
			PartMeshes.Add(Part < NumParts ? MakeMesh(Looks[Part].Name, Part == 0) : nullptr);
		}
	}
	WarningMesh = MakeMesh(TEXT("Varselstreker"), false);
	ShotMesh = MakeMesh(TEXT("Fiendekuler"), false);
}

UInstancedStaticMeshComponent* AHordeManager::MakeMesh(const TCHAR* Name, bool bShadow)
{
	UInstancedStaticMeshComponent* Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->bDisableCollision = true;
	Mesh->bReceivesDecals = false;
	// Alt flytter seg hver rute.
	Mesh->SetCastShadow(bShadow);
	Mesh->bAffectDynamicIndirectLighting = false;
	Mesh->bAffectDistanceFieldLighting = false;
	Mesh->bVisibleInRayTracing = false;
	return Mesh;
}

void AHordeManager::BeginPlay()
{
	Super::BeginPlay();

	constexpr int32 NumSlots = EnemyKinds::FirstSlot(EHordeKind::Bellwether);
	SentFlash.Init(0, NumSlots);
	SentTint.Init(0, NumSlots);
	for (int32 Kind = 0; Kind < MonsterLook::NumKinds; ++Kind) { SetUpKind(static_cast<EHordeKind>(Kind)); }
	// -HordeMoenster=Ring|Stream|Clusters: bare dette, foerste gang etter 8 sekunder, til bilder og proeving.
	FString PatternName;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeMoenster="), PatternName))
	{
		const TCHAR* const Names[] = { TEXT("Ring"), TEXT("Stream"), TEXT("Clusters") };
		for (int32 Index = 0; Index < static_cast<int32>(EHordePattern::Count); ++Index)
		{
			if (PatternName == Names[Index]) { Patterns.Force(static_cast<EHordePattern>(Index), 8.f); }
		}
	}
	SetUpPool(Warnings, WarningMesh, HordeCube, HordeMaxWarnings);
	SetUpPool(ShotBalls, ShotMesh, HordeSphere, HordeMaxShotBalls);

	// -HordeUtenSkygge: maal hva fiendeskyggene koster.
	if (FParse::Param(FCommandLine::Get(), TEXT("HordeUtenSkygge")))
	{
		for (FKindDraw& Kind : Kinds) { Kind.Parts[0].Mesh->SetCastShadow(false); }
	}
	// -HordeFare=4 starter paa det nivaaet, til proever og bilder.
	int32 DangerStart = 1;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeFare="), DangerStart)) { SetDangerStart(DangerStart); Danger.Reset(); }
	// -HordeTrinn=2 gir de to foerste trinnene i Endless fra starten.
	int32 StageStart = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeTrinn="), StageStart)) { Stages.SetStart(StageStart); Stages.Reset(); }
	// -HordeBlanding: den faste bestanden fra -HordeBench faar med alle monstrene.
	bMixedPopulation = FParse::Param(FCommandLine::Get(), TEXT("HordeBlanding"));

	// -HordeEffekt=Burning, Resonance, Rooted, Soaked, Echo, Crushed, Magnetized eller Inked gir alle treff den effekten. -HordeEffektAlle legger den paa hele horden, til ytelsestest.
	FString Forced;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeEffekt="), Forced))
	{
		if (Forced == TEXT("Burning")) { ForcedEffect = EHordeEffect::Burning; }
		else if (Forced == TEXT("Resonance")) { ForcedEffect = EHordeEffect::Resonance; }
		else if (Forced == TEXT("Rooted")) { ForcedEffect = EHordeEffect::Rooted; }
		else if (Forced == TEXT("Soaked")) { ForcedEffect = EHordeEffect::Soaked; }
		else if (Forced == TEXT("Echo")) { ForcedEffect = EHordeEffect::Echo; }
		else if (Forced == TEXT("Crushed")) { ForcedEffect = EHordeEffect::Crushed; }
		else if (Forced == TEXT("Magnetized")) { ForcedEffect = EHordeEffect::Magnetized; }
		else if (Forced == TEXT("Inked")) { ForcedEffect = EHordeEffect::Inked; }
	}
	bEffectOnAll = FParse::Param(FCommandLine::Get(), TEXT("HordeEffektAlle"));
	Effects = GetWorld()->SpawnActor<AEffectManager>();
	Bosses = GetWorld()->SpawnActor<ABossManager>();
	SecondBoss = GetWorld()->SpawnActor<ABossManager>();
	if (Bosses) { Bosses->SetPartner(SecondBoss); }
	Chests = GetWorld()->SpawnActor<AChestManager>();

	RunSeed = static_cast<int32>(FPlatformTime::Cycles() & 0x7fffffff);
	// -HordeFroe=7 gir samme horde hver gang, til maalinger.
	FParse::Value(FCommandLine::Get(), TEXT("HordeFroe="), RunSeed);
	Sim.Reset(RunSeed);
}

void AHordeManager::SetUpKind(EHordeKind Kind)
{
	const int32 Index = static_cast<int32>(Kind);
	FKindDraw& Look = Kinds[Index];
	const int32 NumSlots = EnemyKinds::Get(Kind).Slots;
	Look.FirstSlot = EnemyKinds::FirstSlot(Kind);
	Look.WasVisible.Init(0, NumSlots);
	Look.IsVisible.Init(0, NumSlots);

	// Pekerne settes her og ikke i konstruktoeren, saa de alltid gjelder denne instansen.
	const FString ModelPath = MonsterLook::GetModel(Kind).Path;
	UStaticMesh* Model = FPackageName::DoesPackageExist(ModelPath) ? LoadObject<UStaticMesh>(nullptr, *ModelPath) : nullptr;
	if (Model)
	{
		Look.bModel = true;
		Look.NumParts = 1;
		FPart& Part = Look.Parts[0];
		Part.Mesh = PartMeshes[Index * MonsterLook::MaxParts];
		Part.ChargeGlow = 2.5f;
		Part.bFlash = true;
		Part.Mesh->SetStaticMesh(Model);
		SetUpPart(Part, NumSlots, MonsterLook::GetModel(Kind).Tint, MonsterLook::GetModel(Kind).Tint);
		return;
	}

	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, HordeSphere);
	UStaticMesh* Cone = LoadObject<UStaticMesh>(nullptr, HordeCone);
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath);
	const MonsterLook::FPartLook* PartLooks = MonsterLook::GetParts(Kind, Look.NumParts);
	for (int32 PartIndex = 0; PartIndex < Look.NumParts; ++PartIndex)
	{
		const MonsterLook::FPartLook& PartLook = PartLooks[PartIndex];
		FPart& Part = Look.Parts[PartIndex];
		Part.Mesh = PartMeshes[Index * MonsterLook::MaxParts + PartIndex];
		Part.PerSlot = PartLook.PerSlot;
		Part.Glow = PartLook.Glow;
		Part.ChargeGlow = PartLook.ChargeGlow;
		Part.bFlash = PartLook.bFlash;
		if (UStaticMesh* Shape = PartLook.bCone ? Cone : Sphere) { Part.Mesh->SetStaticMesh(Shape); }
		if (Material) { Part.Mesh->SetMaterial(0, Material); }
		SetUpPart(Part, NumSlots, FLinearColor(PartLook.ColorA), FLinearColor(PartLook.ColorB));
	}
}

void AHordeManager::SetUpPart(FPart& Part, int32 NumSlots, const FLinearColor& ColorA, const FLinearColor& ColorB)
{
	// Fast antall hele spillet. Forrige transform gir riktige bevegelsesvektorer, ellers smoerer TSR.
	UInstancedStaticMeshComponent* Mesh = Part.Mesh;
	const int32 Count = NumSlots * Part.PerSlot;
	Mesh->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Mesh->SetHasPerInstancePrevTransforms(true);
	TArray<FTransform> Hidden;
	Hidden.Init(HordeHidden, Count);
	Mesh->AddInstances(Hidden, false, false, false);

	// Fargen foelger tegneplassen, saa bare treffblinket maa oppdateres senere.
	TArray<float> Data;
	Data.Reserve(Count * Hordespill::ToonCustomDataFloats);
	for (int32 Slot = 0; Slot < NumSlots; ++Slot)
	{
		const FLinearColor Color = FMath::Lerp(ColorA, ColorB, HordeMix(Slot));
		for (int32 Copy = 0; Copy < Part.PerSlot; ++Copy)
		{
			Data.Add(Color.R);
			Data.Add(Color.G);
			Data.Add(Color.B);
			Data.Add(0.f);
			Data.Add(Part.Glow);
		}
	}
	Mesh->SetCustomData(0, Count - 1, TConstArrayView<float>(Data), false);
	Mesh->MarkRenderStateDirty();
}

void AHordeManager::SetUpPool(FPool& Pool, UInstancedStaticMeshComponent* Mesh, const TCHAR* MeshPath, int32 Count)
{
	if (UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, MeshPath)) { Mesh->SetStaticMesh(Shape); }
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath)) { Mesh->SetMaterial(0, Material); }
	Pool.Mesh = Mesh;
	Pool.Transforms.Init(HordeHidden, Count);
	Pool.Data.Init(0.f, Count * Hordespill::ToonCustomDataFloats);
	Mesh->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Mesh->AddInstances(Pool.Transforms, false, false, false);
}

// --- Grensesnitt ---

void AHordeManager::ResetForRun()
{
	Numbers.Reset();
	ReactionNames.Reset();
	Sim.Reset(++RunSeed);
	for (int32& Kills : KillsByKind) { Kills = 0; }
	Flowers = 0;
	Brain.Reset();
	Patterns.Reset(RunSeed);
	Danger.Reset();
	Stages.Reset(Plan.bStages);
	Shots.Reset();
	Scrap.Reset();
	Wildfire.Reset();
	Steam.Reset();
	Events = FHordeHendelser();
	if (Effects) { Effects->ResetForRun(); }
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const FTrainingSetup* Setup = GameMode ? GameMode->GetTraining() : nullptr;
	if (Setup) { Training.Reset(*Setup, RunSeed); }
	// Kopien gjelder hele runden. Uten valgte regler er alt 1.
	Rules = GameMode ? GameMode->GetChallenges() : FChallenges();
	if (Bosses)
	{
		Bosses->SetRules(Rules.GetSpeedScale(), Rules.GetBossTimeScale());
		Bosses->ResetForRun(Plan, Setup);
	}
	if (Chests) { Chests->ResetForRun(); }
}

bool AHordeManager::FindNearest(const FVector& From, float Range, FVector& OutLocation, FVector& OutVelocity) const
{
	const int32 Index = Sim.FindNearest(FVector2f(FVector2D(From)), Range);
	if (Index == INDEX_NONE) { return false; }
	OutLocation = HordeTo3D(Sim.GetPosition(Index), Sim.GetRadius(Index) * 0.8f);
	OutVelocity = HordeTo3D(Sim.GetVelocity(Index), 0.f);
	return true;
}

bool AHordeManager::FindMagnet(const FVector& From, float Range, FVector& OutLocation) const
{
	const int32 Index = Sim.FindNearest(FVector2f(FVector2D(From)), Range, EHordeEffect::Magnetized);
	if (Index == INDEX_NONE) { return false; }
	OutLocation = HordeTo3D(Sim.GetPosition(Index), 0.f);
	return true;
}

FHordeHit AHordeManager::HitAlongSegment(const FVector& Start, const FVector& End, float Radius, float Damage, float Knockback, EHordeEffect Effect, EHordeDamage Source)
{
	const FHordeSimHit SimHit = Sim.HitAlongSegment(FVector2f(FVector2D(Start)), FVector2f(FVector2D(End)), Radius, PickDamage(Damage), Knockback, PickEffect(Effect), Source);
	FHordeHit Hit;
	Hit.bHit = SimHit.bHit;
	Hit.bKilled = SimHit.bKilled;
	// Kulas eget sted i treffoeyeblikket.
	if (SimHit.bHit) { Hit.Location = FMath::Lerp(Start, End, static_cast<double>(SimHit.Time)); }
	HandleDeaths();
	return Hit;
}

void AHordeManager::HitInCircle(const FVector& Center, float Radius, float Damage, float Knockback, EHordeEffect Effect, TBitArray<>& Struck, TFunctionRef<void(const FHordeHit&)> OnHit, EHordeDamage Source)
{
	HitInCircle(Center, Radius, Damage, Knockback, Effect, Struck, [](const FVector2f&, float) { return true; }, OnHit, Source);
}

void AHordeManager::HitInCircle(const FVector& Center, float Radius, float Damage, float Knockback, EHordeEffect Effect, TBitArray<>& Struck, FHordeSim::FReaches Reaches, TFunctionRef<void(const FHordeHit&)> OnHit, EHordeDamage Source)
{
	Sim.HitInCircle(FVector2f(FVector2D(Center)), Radius, PickDamage(Damage), Knockback, PickEffect(Effect), Struck, Reaches, [&OnHit](const FHordeSimHit& SimHit)
	{
		FHordeHit Hit;
		Hit.bHit = true;
		Hit.bKilled = SimHit.bKilled;
		Hit.Location = HordeTo3D(SimHit.EnemyPosition, 0.f);
		Hit.Index = SimHit.Index;
		OnHit(Hit);
	}, Source);
	HandleDeaths();
}

int32 AHordeManager::HitTrail(const FVector2f& Start, const FVector2f& End, float Radius, float Damage, float Interval, EHordeEffect Effect, EHordeDamage Source)
{
	const int32 Hits = Sim.HitTrail(Start, End, Radius, Damage, Interval, PickEffect(Effect), Source);
	HandleDeaths();
	return Hits;
}

int32 AHordeManager::HitBurst(const FVector2f& Center, float Radius, float Damage, float Bonus, float Knockback, EHordeEffect Effect, EHordeDamage Source)
{
	const int32 Hits = Sim.HitBurst(Center, Radius, Damage, Bonus, Knockback, PickEffect(Effect), Source);
	HandleDeaths();
	return Hits;
}

void AHordeManager::HandleReactions(float DeltaSeconds, bool bActive)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (Effects)
	{
		const float Reach = GameMode ? GameMode->GetFactors().ReactionReach : 1.f;
		for (const FHordeReactionEvent& Event : Sim.GetReactions())
		{
			if (Event.Reaction == EHordeReaction::Wildfire) { Wildfire.Ignite(Event.Position, WildfireRules::IgniteRadius * Reach, Effects->GetFlowers()); }
		}
		Wildfire.Step(DeltaSeconds, Effects->EditFlowers(), Sim, bActive);
	}
	for (const FHordeReactionEvent& Event : Sim.GetReactions())
	{
		if (Event.Reaction == EHordeReaction::Steam) { Steam.Add(Event.Position); }
	}
	Steam.SetReach(GameMode ? GameMode->GetFactors().SteamReach : 1.f);
	Steam.Step(DeltaSeconds, Sim, bActive);
	ReactionNames.Step(DeltaSeconds);
	ReactionNames.Add(Sim.GetReactions());
	Sim.ClearReactions();
}

void AHordeManager::HandleDeaths()
{
	if (Sim.GetDeaths().Num() == 0) { return; }
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const bool bRewards = !GameMode || !GameMode->GetTraining();
	// Training Ground gir verken EXP eller kister. Boss Rush gir ett kortvalg i stedet.
	const bool bLoot = bRewards && !(GameMode && GameMode->GetRush());
	if (APickupManager* Pickups = GameMode && bLoot ? GameMode->GetPickups() : nullptr)
	{
		for (const FHordeDeath& Death : Sim.GetDeaths())
		{
			const FHordeKindStats& Stats = EnemyKinds::Get(Death.Kind);
			Pickups->DropSplit(EPickupType::Exp, HordeTo3D(Death.Position, 0.f), Stats.Exp, Stats.Radius * 0.6f);
			Pickups->OfferLodestone(HordeTo3D(Death.Position, 0.f));
		}
	}
	for (const FHordeDeath& Death : Sim.GetDeaths())
	{
		++KillsByKind[static_cast<int32>(Death.Kind)];
		Flowers += Death.bFlower ? 1 : 0;
		if (Death.bFlower && Effects) { Effects->AddFlower(Death.Position); }
		if (Death.bScrap) { Scrap.Drop(Death.Position); }
		// Paa Training Ground kommer bossen igjen og igjen, uten opptrinn.
		if (Bosses && bRewards && EnemyKinds::IsBoss(Death.Kind)) { Bosses->NoteFinalHit(Death.LastHit); }
		if (Chests && bLoot && EnemyKinds::IsBoss(Death.Kind)) { Chests->Drop(Death.Position, Death.Kind); }
	}
	Sim.ClearDeaths();
}

bool AHordeManager::IsSurrounding(const FVector& Place) const
{
	const FVector2f Middle{ FVector2D(Place) };
	TArray<FVector2f> Offsets;
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		if (Sim.IsAlive(Index)) { Offsets.Add(Sim.GetPosition(Index) - Middle); }
	}
	return FRundeTreffLogg::IsSurrounded(Offsets);
}

int32 AHordeManager::GetAliveCount() const { return Sim.GetAliveCount(); }
int32 AHordeManager::GetKillCount() const { return Sim.GetKillCount(); }

int32 AHordeManager::GetKillCount(EHordeKind Kind) const
{
	int32 Kills = KillsByKind[static_cast<int32>(Kind)];
	// Runden kan ende mellom drapet og HandleDeaths.
	for (const FHordeDeath& Death : Sim.GetDeaths()) { Kills += Death.Kind == Kind ? 1 : 0; }
	return Kills;
}

int32 AHordeManager::GetFlowerCount() const
{
	int32 Count = Flowers;
	for (const FHordeDeath& Death : Sim.GetDeaths()) { Count += Death.bFlower ? 1 : 0; }
	return Count;
}

void AHordeManager::SetFixedPopulation(int32 Count)
{
	FixedPopulation = Count;
	if (Count < 0) { return; }
	if (const AHordeGameMode* GameMode = AHordeGameMode::Get(this))
	{
		if (const AIldriPawn* Ildri = GameMode->GetIldri()) { PlayerPosition = FVector2f(FVector2D(Ildri->GetActorLocation())); }
	}
	Sim.SetPopulation(Count, PlayerPosition, bMixedPopulation);
}

void AHordeManager::SetActorHiddenInGame(bool bNewHidden)
{
	Super::SetActorHiddenInGame(bNewHidden);
	if (Effects) { Effects->SetActorHiddenInGame(bNewHidden); }
	if (Bosses) { Bosses->SetActorHiddenInGame(bNewHidden); }
	if (SecondBoss) { SecondBoss->SetActorHiddenInGame(bNewHidden); }
	if (Chests) { Chests->SetActorHiddenInGame(bNewHidden); }
}

// --- Per rute ---

void AHordeManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	if (Ildri)
	{
		PlayerPosition = FVector2f(FVector2D(Ildri->GetActorLocation()));
		if (!bHasTickPrerequisite)
		{
			// Spilleren flytter seg foerst, saa horden ikke henger en rute etter.
			AddTickPrerequisiteActor(Ildri);
			bHasTickPrerequisite = true;
		}
	}

	const bool bChase = Ildri && Ildri->IsAlive() && !GameMode->IsRunOver();
	// Rett etter en seier holder horden avstand.
	const bool bHunt = bChase && !(Bosses && Bosses->GetMoments().IsCalm());
	if (FixedPopulation >= 0)
	{
		if (Sim.GetAliveCount() != FixedPopulation) { Sim.SetPopulation(FixedPopulation, PlayerPosition, bMixedPopulation); }
	}
	else if (bChase && GameMode->GetTraining()) { Training.Step(DeltaSeconds, PlayerPosition, Sim); }
	else if (bChase && Plan.bHorde)
	{
		const float RunTime = GameMode->GetRunTime();
		Danger.Step(RunTime);
		Sim.SetStrength(Danger.GetStrength());
		FString Ignored;
		Stages.Step(RunTime, !Bosses || (!Bosses->GetMoments().IsTakingOver() && !Bosses->GetMoments().IsCalm() && Bosses->GetAnnouncement(Ignored) <= 0.f));
		Sim.SetPace(Stages.GetPace() * Rules.GetSpeedScale());
		if (Bosses) { Bosses->SetPair(Plan.bBosses && Stages.Has(EHordeStage::TwoBosses)); }
		float BossTime = UE_BIG_NUMBER;
		EHordeKind Living = EHordeKind::Count;
		FVector2f Where(0.f, 0.f);
		// Uten de faste bossene er det ingen neste, og da skal moenstrene gaa som vanlig til en boss faktisk er her.
		const bool bBoss = Bosses && !Bosses->GetNextBossTime(BossTime) && (Plan.bBosses || Bosses->GetBossPlace(Living, Where));
		Patterns.Step(RunTime, PlayerPosition, bBoss, BossTime, Sim);
		Sim.SetSpawnScale((Bosses ? Bosses->GetSpawnScale() : 1.f) * Patterns.GetSpawnScale() * Stages.GetSpawnScale() * Rules.GetHordeScale());
		const FStorySim* Story = GameMode->GetStory();
		Sim.UpdateSpawning(Story ? Story->GetHordeTime(RunTime) : RunTime, PlayerPosition);
	}

	if (bEffectOnAll && bChase)
	{
		for (int32 Index = 0; Index < Sim.Num(); ++Index) { Sim.ApplyEffect(Index, ForcedEffect); }
	}
	Brain.Step(DeltaSeconds, PlayerPosition, Sim, Shots, bHunt);
	// Fast bestand er til maaling og bilder, uten bosser.
	if (Bosses && FixedPopulation < 0 && GameMode) { Bosses->BeforeStep(DeltaSeconds, GameMode->GetRunTime(), PlayerPosition, bChase, Sim, Shots, Ildri); }
	Sim.Step(DeltaSeconds, PlayerPosition, bHunt);
	Events.ScrapHits += Scrap.Step(FMath::Min(DeltaSeconds, HordeMaxShotFrame), Sim, bHunt);
	HandleReactions(FMath::Min(DeltaSeconds, HordeMaxShotFrame), bHunt);
	HandleDeaths();

	if (bHunt)
	{
		const int32 Toucher = Sim.FindTouching(PlayerPosition);
		if (Toucher != INDEX_NONE) { Ildri->TakeHit(Sim.GetTouchDamage(Toucher), HordeTo3D(Sim.GetPosition(Toucher), 0.f), Sim.GetState(Toucher).Kind); }
	}
	// Kula flyr videre naar hun ikke kunne ta skade. Lange hakk gaar i sakte film, som resten av horden.
	Shots.Step(FMath::Min(DeltaSeconds, HordeMaxShotFrame), PlayerPosition, bHunt, [this, Ildri](const FEnemyShot& Shot)
	{
		return Ildri->TakeHit(Shot.Damage * Sim.GetDamageScale(Shot.Kind), HordeTo3D(Shot.Position - Shot.Velocity * 0.1f, 0.f), Shot.Kind, true);
	});
	DrawClock = FMath::Fmod(DrawClock + DeltaSeconds, 60.f);
	Draw();
	if (Effects)
	{
		for (const FHordeWave& Wave : Sim.GetWaves()) { Effects->AddWave(Wave); }
		for (const FHordeEcho& Echo : Sim.GetEchoes()) { Effects->AddEcho(Echo); }
		for (const FHordeLeap& Leap : Sim.GetLeaps()) { Effects->AddLeap(Leap); }
		for (const FVector2f& Burst : Sim.GetBursts()) { Effects->AddBurst(Burst); }
		Effects->Update(DeltaSeconds, Sim, Scrap, Wildfire, Steam);
	}
	Events.Waves += Sim.GetWaves().Num();
	Events.Echoes += Sim.GetEchoes().Num();
	Sim.ClearWaves();
	Sim.ClearEchoes();
	Sim.ClearAwakeningEvents();

	const UInnstillingLagring* Settings = UInnstillingLagring::Get();
	const EMenyskadetall Wanted = Settings ? Settings->GetDamageNumbers() : EMenyskadetall::All;
	Numbers.Step(DeltaSeconds);
	Numbers.Add(Sim.GetMarks(), Wanted);
	Sim.ClearMarks();
	Sim.SetMarking(Wanted != EMenyskadetall::Off);
	if (Bosses) { Bosses->Update(DeltaSeconds, Sim); }
	// Sist, for kisten kan stoppe runden.
	if (Chests && GameMode) { Chests->Update(DeltaSeconds, PlayerPosition, bChase && FixedPopulation < 0, *GameMode); }
}

void AHordeManager::Draw()
{
	DrawEnemies();
	DrawWarnings();
	DrawShots();
}

void AHordeManager::DrawEnemies()
{
	const TArray<FHordeDying>& Dying = Sim.GetDying();
	const int32 NumEnemies = Sim.Num();

	// Bossene har egne tegneplasser bakerst, og tegnes ikke her.
	for (FKindDraw& Kind : Kinds) { Kind.UsedSlots = 0; }
	Tough.Reset();
	auto Count = [this](EHordeKind Kind, int32 Slot)
	{
		if (EnemyKinds::IsBoss(Kind)) { return; }
		FKindDraw& Look = Kinds[static_cast<int32>(Kind)];
		Look.UsedSlots = FMath::Max(Look.UsedSlots, Slot - Look.FirstSlot + 1);
	};
	for (int32 Index = 0; Index < NumEnemies; ++Index)
	{
		if (!Sim.IsAlive(Index)) { continue; }
		const EHordeKind Kind = Sim.GetState(Index).Kind;
		Count(Kind, Sim.GetState(Index).Slot);
		if (EnemyKinds::IsTough(Kind)) { Tough.Add(Index); }
	}
	for (const FHordeDying& Dead : Dying) { Count(Dead.Kind, Dead.Slot); }

	bool bAny = false;
	for (FKindDraw& Kind : Kinds)
	{
		// Ta med plassene som var i bruk forrige rute, saa de blir skjult.
		Kind.NumDrawn = FMath::Max(Kind.UsedSlots, Kind.LastUsedSlots);
		Kind.LastUsedSlots = Kind.UsedSlots;
		if (Kind.NumDrawn == 0) { continue; }
		bAny = true;
		Swap(Kind.WasVisible, Kind.IsVisible);
		FMemory::Memzero(Kind.IsVisible.GetData(), Kind.IsVisible.Num());
		for (int32 PartIndex = 0; PartIndex < Kind.NumParts; ++PartIndex)
		{
			FPart& Part = Kind.Parts[PartIndex];
			Swap(Part.Now, Part.Before);
			Part.Now.SetNum(Kind.NumDrawn * Part.PerSlot, EAllowShrinking::No);
			Part.Before.SetNum(Kind.NumDrawn * Part.PerSlot, EAllowShrinking::No);
		}
	}
	if (!bAny) { return; }

	// Hver fiende skriver bare til sin egen plass, saa dette er trygt i parallell.
	ParallelFor(TEXT("HordePose"), NumEnemies, 128, [this](int32 Index)
	{
		if (!Sim.IsAlive(Index) || EnemyKinds::IsBoss(Sim.GetState(Index).Kind)) { return; }
		WriteSlot(Sim.GetState(Index).Kind, Sim.GetState(Index).Slot, MonsterLook::MakePose(Sim, Index));
	});
	for (const FHordeDying& Dead : Dying)
	{
		if (!EnemyKinds::IsBoss(Dead.Kind)) { WriteSlot(Dead.Kind, Dead.Slot, MonsterLook::MakePose(Dead)); }
	}

	for (FKindDraw& Kind : Kinds)
	{
		for (int32 Slot = 0; Slot < Kind.NumDrawn; ++Slot)
		{
			if (Kind.IsVisible[Slot] && Kind.WasVisible[Slot]) { continue; }
			for (int32 PartIndex = 0; PartIndex < Kind.NumParts; ++PartIndex)
			{
				FPart& Part = Kind.Parts[PartIndex];
				for (int32 Item = Slot * Part.PerSlot; Item < (Slot + 1) * Part.PerSlot; ++Item)
				{
					if (!Kind.IsVisible[Slot]) { Part.Now[Item] = HordeHidden; }
					// Ny eller nettopp skjult: ingen bevegelsesvektor.
					Part.Before[Item] = Part.Now[Item];
				}
			}
		}
	}

	// Treffblink. Egen runde, fordi komponentene ikke taaler parallelle kall.
	for (int32 Index = 0; Index < NumEnemies; ++Index)
	{
		const FHordeEnemyState& State = Sim.GetState(Index);
		if (!Sim.IsAlive(Index) || EnemyKinds::IsBoss(State.Kind)) { continue; }
		// Fargen foerst, for den sender ogsaa forrige blink. Doende beholder fargen til plassen brukes igjen.
		SetTint(State.Kind, State.Slot, Sim.GetEffects(Index), FMonsterSim::GetCharge(State));
		SetFlash(State.Kind, State.Slot, State.Flash);
	}
	for (const FHordeDying& Dead : Dying)
	{
		if (!EnemyKinds::IsBoss(Dead.Kind)) { SetFlash(Dead.Kind, Dead.Slot, FMath::Clamp(1.2f - Dead.Age / FHordeSim::DeathDuration, 0.f, 1.f)); }
	}

	for (FKindDraw& Kind : Kinds)
	{
		if (Kind.NumDrawn == 0) { continue; }
		for (int32 PartIndex = 0; PartIndex < Kind.NumParts; ++PartIndex)
		{
			FPart& Part = Kind.Parts[PartIndex];
			if (Part.Mesh->GetStaticMesh()) { Part.Mesh->BatchUpdateInstancesTransforms(0, Part.Now, Part.Before, false, false, true); }
		}
	}
}

void AHordeManager::WriteSlot(EHordeKind Kind, int32 Slot, const FMonsterPose& Pose)
{
	FKindDraw& Look = Kinds[static_cast<int32>(Kind)];
	const int32 Local = Slot - Look.FirstSlot;
	Look.IsVisible[Local] = 1;
	if (Look.bModel)
	{
		Look.Parts[0].Now[Local] = MonsterLook::WriteModel(Kind, Pose);
		return;
	}
	FTransform* Out[MonsterLook::MaxParts] = {};
	for (int32 PartIndex = 0; PartIndex < Look.NumParts; ++PartIndex) { Out[PartIndex] = &Look.Parts[PartIndex].Now[Local * Look.Parts[PartIndex].PerSlot]; }
	MonsterLook::WriteShapes(Kind, Pose, Out);
}

void AHordeManager::SetTint(EHordeKind Kind, int32 Slot, const FHordeEffects& On, float Charge)
{
	const int32 Charged = FMath::RoundToInt(Charge * 15.f);
	const FShownEffects Shown(On);
	const uint16 Tint = static_cast<uint16>(Shown.GetKey() | Charged << FShownEffects::KeyBits);
	if (SentTint[Slot] == Tint) { return; }
	SentTint[Slot] = Tint;

	FKindDraw& Look = Kinds[static_cast<int32>(Kind)];
	const int32 Local = Slot - Look.FirstSlot;
	FLinearColor Base = MonsterLook::GetModel(Kind).Tint;
	if (!Look.bModel)
	{
		int32 NumParts = 0;
		const MonsterLook::FPartLook& BodyLook = *MonsterLook::GetParts(Kind, NumParts);
		Base = FMath::Lerp(FLinearColor(BodyLook.ColorA), FLinearColor(BodyLook.ColorB), HordeMix(Local));
	}
	float Glow = 0.f;
	const FLinearColor Color = AEffectManager::TintBody(Base, Shown, Glow);
	FPart& Body = Look.Parts[0];
	const float Data[Hordespill::ToonCustomDataFloats] = { Color.R, Color.G, Color.B, SentFlash[Slot] / 255.f, Glow + Body.ChargeGlow * Charged / 15.f };
	for (int32 Copy = 0; Copy < Body.PerSlot; ++Copy) { Body.Mesh->SetCustomData(Local * Body.PerSlot + Copy, MakeArrayView(Data), false); }

	for (int32 PartIndex = 1; PartIndex < Look.NumParts; ++PartIndex)
	{
		FPart& Part = Look.Parts[PartIndex];
		if (Part.ChargeGlow <= 0.f) { continue; }
		for (int32 Copy = 0; Copy < Part.PerSlot; ++Copy) { Part.Mesh->SetCustomDataValue(Local * Part.PerSlot + Copy, 4, Part.Glow + Part.ChargeGlow * Charged / 15.f, false); }
	}
}

void AHordeManager::SetFlash(EHordeKind Kind, int32 Slot, float Flash)
{
	const uint8 Quantized = static_cast<uint8>(FMath::RoundToInt(FMath::Clamp(Flash, 0.f, 1.f) * 255.f));
	if (SentFlash[Slot] == Quantized) { return; }
	SentFlash[Slot] = Quantized;
	FKindDraw& Look = Kinds[static_cast<int32>(Kind)];
	const int32 Local = Slot - Look.FirstSlot;
	for (int32 PartIndex = 0; PartIndex < Look.NumParts; ++PartIndex)
	{
		FPart& Part = Look.Parts[PartIndex];
		if (!Part.bFlash) { continue; }
		for (int32 Copy = 0; Copy < Part.PerSlot; ++Copy) { Part.Mesh->SetCustomDataValue(Local * Part.PerSlot + Copy, 3, Quantized / 255.f, false); }
	}
}

// --- Varsler og kuler ---

void AHordeManager::PushArrow(const FVector& Tip, const FVector& Way, const FLinearColor& Color, float Glow)
{
	const FVector Aside(-Way.Y, Way.X, 0.0);
	const double Yaw = FMath::Atan2(Way.Y, Way.X);
	const FLinearColor Dark(FColor(0x24, 0x10, 0x20));
	for (const double Side : { -1.0, 1.0 })
	{
		const FQuat Slant(FVector::UpVector, Yaw + 2.35 * Side);
		const FVector Place = Tip - Way * 44.0 + Aside * (44.0 * Side);
		Push(Warnings, Place + FVector(0.0, 0.0, 10.0), FVector(142.0, 40.0, 12.0), Slant, Dark, 0.f);
		Push(Warnings, Place + FVector(0.0, 0.0, 18.0), FVector(130.0, 22.0, 12.0), Slant, Color, Glow);
	}
}

void AHordeManager::DrawPattern()
{
	const FPatternView& View = Patterns.GetView();
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (!View.IsShown() || !GameMode || GameMode->IsRunOver()) { return; }
	const FVector Middle = HordeTo3D(PlayerPosition, 0.f);
	const FLinearColor Alarm(FColor(0xFF, 0x4A, 0x1C));
	const float Glow = 1.4f + 0.8f * FMath::Sin(DrawClock * 12.f);
	const double Flow = FMath::Frac(DrawClock * 1.6f) * 70.0;

	if (View.Kind == EHordePattern::Ring)
	{
		const FLinearColor Dark(FColor(0x24, 0x10, 0x20));
		constexpr double Step = UE_DOUBLE_TWO_PI / HordeRingParts;
		for (int32 Index = 0; Index < HordeRingParts; ++Index)
		{
			// Tegnes fra aapningen og rundt, saa den aldri dekkes.
			const double Angle = Step * (Index + 0.5);
			if (Angle < PatternTuning::RingOpening * 0.5 || Angle > UE_DOUBLE_TWO_PI - PatternTuning::RingOpening * 0.5) { continue; }
			if (Angle > UE_DOUBLE_TWO_PI * FMath::Min(1.f, View.Progress * 3.f)) { break; }
			const double World = Angle + View.Opening;
			const FVector Place = Middle + FVector(FMath::Cos(World), FMath::Sin(World), 0.0) * HordePatternRadius;
			const FQuat Turn(FVector::UpVector, World + UE_DOUBLE_HALF_PI);
			Push(Warnings, Place + FVector(0.0, 0.0, 10.0), FVector(62.0, 36.0, 12.0), Turn, Dark, 0.f);
			Push(Warnings, Place + FVector(0.0, 0.0, 18.0), FVector(52.0, 20.0, 12.0), Turn, Alarm, Glow);
		}
		const FVector Out(FMath::Cos(View.Opening), FMath::Sin(View.Opening), 0.0);
		for (const double Far : { 0.0, 110.0 }) { PushArrow(Middle + Out * (HordePatternRadius + Far + Flow), Out, FLinearColor(Hordespill::Cream), 1.6f); }
		return;
	}
	for (int32 Index = 0; Index < View.NumAngles; ++Index)
	{
		// Peker innover, fra der de kommer.
		const FVector Out(FMath::Cos(View.Angles[Index]), FMath::Sin(View.Angles[Index]), 0.0);
		const int32 Arrows = View.Kind == EHordePattern::Stream ? 3 : 1;
		for (int32 Arrow = 0; Arrow < Arrows; ++Arrow) { PushArrow(Middle + Out * (HordePatternRadius + 110.0 * Arrow - Flow), Out * -1.0, Alarm, Glow); }
	}
}

void AHordeManager::DrawWarnings()
{
	Warnings.Used = 0;
	DrawPattern();
	const int32 NumEnemies = Sim.GetAliveCount(EHordeKind::Lancer) > 0 ? Sim.Num() : 0;
	const FLinearColor Aiming(FColor(0xFF, 0x4A, 0x1C));
	const FLinearColor Locked(FColor(0xFF, 0xC0, 0x70));
	for (int32 Index = 0; Index < NumEnemies; ++Index)
	{
		const FHordeEnemyState& State = Sim.GetState(Index);
		if (!Sim.IsAlive(Index) || !FMonsterSim::IsAiming(State)) { continue; }
		const double Length = State.Aim.Size();
		if (Length < 1.0) { continue; }
		const bool bLocked = State.ModeTime <= MonsterRules::LancerLockTime;
		const double Charge = FMonsterSim::GetCharge(State);
		const FVector Way = HordeTo3D(State.Aim, 0.f) / Length;
		const FVector Side(-Way.Y, Way.X, 0.0);
		const FQuat Turn(FVector::UpVector, FMath::Atan2(Way.Y, Way.X));
		const double Radius = Sim.GetRadius(Index);
		const FVector Start = HordeTo3D(Sim.GetPosition(Index), 14.f) + Way * Radius;
		const FLinearColor& Color = bLocked ? Locked : Aiming;
		// Midtstreken vokser fram mens den lader. Sidestrekene viser hvor bredt den stormer.
		const double Reach = Length * FMath::Min(1.0, Charge / (1.0 - MonsterRules::LancerLockTime / MonsterRules::LancerAimTime));
		const double Rail = Length * FMath::Min(1.0, Charge * 5.0);
		Push(Warnings, Start + Way * (Reach * 0.5), FVector(Reach, bLocked ? 26.0 : 14.0, 5.0), Turn, Color, bLocked ? 3.f : 1.8f);
		for (const double Edge : { -1.0, 1.0 }) { Push(Warnings, Start + Way * (Rail * 0.5) + Side * (Edge * Radius), FVector(Rail, 6.0, 5.0), Turn, Color, bLocked ? 2.4f : 1.2f); }
	}
	Flush(Warnings);
}

void AHordeManager::DrawShots()
{
	ShotBalls.Used = 0;
	const FLinearColor Violet(FColor(0xA6, 0x3C, 0xFF));
	const FLinearColor Pale(FColor(0xF4, 0xE6, 0xFF));
	const FLinearColor Shade(FColor(0x24, 0x14, 0x34));
	// Kameraet ser 45 grader ned langs +X. Kjernen skyves mot det, for materialet er ugjennomsiktig.
	const FVector ToCamera(-0.7071, 0.0, 0.7071);
	for (const FEnemyShot& Shot : Shots.GetShots())
	{
		const double Grow = FMath::Min(1.f, 0.5f + Shot.Age * 5.f) * FMath::Clamp(Shot.Life / 0.25f, 0.f, 1.f);
		const double Radius = Shot.Radius * 1.25 * Grow * (1.0 + 0.09 * FMath::Sin(Shot.Age * 13.f));
		const FVector Center = HordeTo3D(Shot.Position, 58.f);
		Push(ShotBalls, Center, FVector(Radius * 2.0), FQuat::Identity, Violet, 2.2f);
		Push(ShotBalls, Center + ToCamera * (Radius * 0.62), FVector(Radius * 1.05), FQuat::Identity, Pale, 3.2f);
		// Moerk flekk paa bakken, saa man ser hvor den faktisk er.
		Push(ShotBalls, HordeTo3D(Shot.Position, 4.f), FVector(Shot.Radius * 2.2 * Grow, Shot.Radius * 2.2 * Grow, 5.0), FQuat::Identity, Shade, 0.f);
	}
	Flush(ShotBalls);
}

void AHordeManager::Push(FPool& Pool, const FVector& Location, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float Glow)
{
	if (Pool.Used >= Pool.Transforms.Num()) { return; }
	// Grunnformene er 100 cm.
	Pool.Transforms[Pool.Used] = FTransform(Rotation, Location, Diameter / 100.0);
	float* Values = &Pool.Data[Pool.Used * Hordespill::ToonCustomDataFloats];
	Values[0] = Color.R;
	Values[1] = Color.G;
	Values[2] = Color.B;
	Values[3] = 0.f;
	Values[4] = Glow;
	++Pool.Used;
}

void AHordeManager::Flush(FPool& Pool)
{
	for (int32 Index = Pool.Used; Index < Pool.LastUsed; ++Index) { Pool.Transforms[Index] = HordeHidden; }
	const int32 Changed = FMath::Max(Pool.Used, Pool.LastUsed);
	Pool.LastUsed = Pool.Used;
	if (Changed == 0) { return; }
	Pool.Mesh->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(Pool.Transforms.GetData(), Changed), false, false, true);
	if (Pool.Used > 0)
	{
		Pool.Mesh->SetCustomData(0, Pool.Used - 1, TConstArrayView<float>(Pool.Data.GetData(), Pool.Used * Hordespill::ToonCustomDataFloats), false);
	}
}
