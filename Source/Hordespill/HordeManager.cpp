#include "HordeManager.h"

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
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "PickupManager.h"

namespace
{
	enum EHordePart { HordeBody, HordeHorns, HordeEyes };

	// Skala 0 i origo: tegnes ikke, og utvider ikke bounds utenfor arenaen.
	const FColor HordeBodyDark(0x2B, 0x20, 0x31);
	const FColor HordeBodyLight(0x4A, 0x2A, 0x52);
	const FTransform HordeHidden(FQuat(0.0, 0.0, 0.0, 1.0), FVector(0.0, 0.0, 0.0), FVector(0.0, 0.0, 0.0));

	FVector HordeTo3D(const FVector2f& Value, float Z)
	{
		return FVector(Value.X, Value.Y, Z);
	}
}

AHordeManager::AHordeManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));

	Body = MakePart(TEXT("Kropp"), HordeBody, 1, true);
	Horns = MakePart(TEXT("Horn"), HordeHorns, 2, false);
	Eyes = MakePart(TEXT("Oyne"), HordeEyes, 2, false);
}

UInstancedStaticMeshComponent* AHordeManager::MakePart(const TCHAR* Name, int32 PartIndex, int32 PerSlot, bool bShadow)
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
	// Alt flytter seg hver rute. Bare kroppen kaster skygge, horn og oeyne synes knapt i den.
	Mesh->SetCastShadow(bShadow);
	Mesh->bAffectDynamicIndirectLighting = false;
	Mesh->bAffectDistanceFieldLighting = false;
	Mesh->bVisibleInRayTracing = false;
	Parts[PartIndex].PerSlot = PerSlot;
	return Mesh;
}

void AHordeManager::BeginPlay()
{
	Super::BeginPlay();

	// Settes her og ikke i konstruktoeren, saa pekerne alltid gjelder denne instansen.
	Parts[HordeBody].Mesh = Body;
	Parts[HordeHorns].Mesh = Horns;
	Parts[HordeEyes].Mesh = Eyes;

	WasVisible.Init(0, FHordeSim::MaxSlots);
	IsVisible.Init(0, FHordeSim::MaxSlots);
	SentFlash.Init(0, FHordeSim::MaxSlots);
	SentTint.Init(0, FHordeSim::MaxSlots);

	const TCHAR* const Sphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");
	const TCHAR* const Cone = TEXT("/Engine/BasicShapes/Cone.Cone");
	SetUpPart(Parts[HordeBody], Sphere, FLinearColor(HordeBodyDark), FLinearColor(HordeBodyLight), 0.f);
	SetUpPart(Parts[HordeHorns], Cone, FLinearColor(FColor(0x8A, 0x7E, 0x92)), FLinearColor(FColor(0xB4, 0xA8, 0xB6)), 0.f);
	SetUpPart(Parts[HordeEyes], Sphere, FLinearColor(FColor(0x2C, 0xF5, 0xC4)), FLinearColor(FColor(0x35, 0xE0, 0xE8)), 2.5f);

	// -HordeUtenSkygge: maal hva fiendeskyggene koster.
	if (FParse::Param(FCommandLine::Get(), TEXT("HordeUtenSkygge"))) { Body->SetCastShadow(false); }

	// -HordeEffekt=Burning, Resonance eller Rooted gir alle treff den effekten. -HordeEffektAlle legger den paa hele horden, til ytelsestest.
	FString Forced;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeEffekt="), Forced))
	{
		if (Forced == TEXT("Burning")) { ForcedEffect = EHordeEffect::Burning; }
		else if (Forced == TEXT("Resonance")) { ForcedEffect = EHordeEffect::Resonance; }
		else if (Forced == TEXT("Rooted")) { ForcedEffect = EHordeEffect::Rooted; }
	}
	bEffectOnAll = FParse::Param(FCommandLine::Get(), TEXT("HordeEffektAlle"));
	Effects = GetWorld()->SpawnActor<AEffectManager>();

	RunSeed = static_cast<int32>(FPlatformTime::Cycles() & 0x7fffffff);
	Sim.Reset(RunSeed);
}

void AHordeManager::SetUpPart(FPart& Part, const TCHAR* MeshPath, const FLinearColor& ColorA, const FLinearColor& ColorB, float Glow)
{
	UInstancedStaticMeshComponent* Mesh = Part.Mesh;
	if (UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, MeshPath)) { Mesh->SetStaticMesh(Shape); }
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath)) { Mesh->SetMaterial(0, Material); }

	// Fast antall hele spillet. Forrige transform gir riktige bevegelsesvektorer, ellers smoerer TSR.
	const int32 Count = FHordeSim::MaxSlots * Part.PerSlot;
	Mesh->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Mesh->SetHasPerInstancePrevTransforms(true);
	TArray<FTransform> Hidden;
	Hidden.Init(HordeHidden, Count);
	Mesh->AddInstances(Hidden, false, false, false);

	// Fargen foelger tegneplassen, saa bare treffblinket maa oppdateres senere.
	TArray<float> Data;
	Data.Reserve(Count * Hordespill::ToonCustomDataFloats);
	for (int32 Slot = 0; Slot < FHordeSim::MaxSlots; ++Slot)
	{
		const float Mix = FMath::Frac(Slot * 0.618034f);
		const FLinearColor Color = ColorA + (ColorB - ColorA) * Mix;
		for (int32 Copy = 0; Copy < Part.PerSlot; ++Copy)
		{
			Data.Add(Color.R);
			Data.Add(Color.G);
			Data.Add(Color.B);
			Data.Add(0.f);
			Data.Add(Glow);
		}
	}
	Mesh->SetCustomData(0, Count - 1, TConstArrayView<float>(Data), false);
	Mesh->MarkRenderStateDirty();
}

// --- Grensesnitt ---

void AHordeManager::ResetForRun()
{
	Sim.Reset(++RunSeed);
	if (Effects) { Effects->ResetForRun(); }
}

bool AHordeManager::FindNearest(const FVector& From, float Range, FVector& OutLocation, FVector& OutVelocity) const
{
	const int32 Index = Sim.FindNearest(FVector2f(FVector2D(From)), Range);
	if (Index == INDEX_NONE) { return false; }
	OutLocation = HordeTo3D(Sim.GetPosition(Index), Sim.GetRadius(Index) * 0.8f);
	OutVelocity = HordeTo3D(Sim.GetVelocity(Index), 0.f);
	return true;
}

FHordeHit AHordeManager::HitAlongSegment(const FVector& Start, const FVector& End, float Radius, float Damage, float Knockback, EHordeEffect Effect)
{
	const FHordeSimHit SimHit = Sim.HitAlongSegment(FVector2f(FVector2D(Start)), FVector2f(FVector2D(End)), Radius, Damage, Knockback, PickEffect(Effect));
	FHordeHit Hit;
	Hit.bHit = SimHit.bHit;
	Hit.bKilled = SimHit.bKilled;
	// Kulas eget sted i treffoeyeblikket.
	if (SimHit.bHit) { Hit.Location = FMath::Lerp(Start, End, static_cast<double>(SimHit.Time)); }
	HandleDeaths();
	return Hit;
}

void AHordeManager::HitInCircle(const FVector& Center, float Radius, float Damage, float Knockback, EHordeEffect Effect, TBitArray<>& Struck, TFunctionRef<void(const FHordeHit&)> OnHit)
{
	Sim.HitInCircle(FVector2f(FVector2D(Center)), Radius, Damage, Knockback, PickEffect(Effect), Struck, [&OnHit](const FHordeSimHit& SimHit)
	{
		FHordeHit Hit;
		Hit.bHit = true;
		Hit.bKilled = SimHit.bKilled;
		Hit.Location = HordeTo3D(SimHit.EnemyPosition, 0.f);
		OnHit(Hit);
	});
	HandleDeaths();
}

int32 AHordeManager::HitTrail(const FVector2f& Start, const FVector2f& End, float Radius, float Damage, float Interval, EHordeEffect Effect)
{
	const int32 Hits = Sim.HitTrail(Start, End, Radius, Damage, Interval, PickEffect(Effect));
	HandleDeaths();
	return Hits;
}

int32 AHordeManager::HitBurst(const FVector2f& Center, float Radius, float Damage, float Bonus, float Knockback, EHordeEffect Effect)
{
	const int32 Hits = Sim.HitBurst(Center, Radius, Damage, Bonus, Knockback, PickEffect(Effect));
	HandleDeaths();
	return Hits;
}

void AHordeManager::HandleDeaths()
{
	if (Sim.GetDeaths().Num() == 0) { return; }
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (APickupManager* Pickups = GameMode ? GameMode->GetPickups() : nullptr)
	{
		for (const FHordeDeath& Death : Sim.GetDeaths()) { Pickups->Drop(EPickupType::Exp, HordeTo3D(Death.Position, 0.f)); }
	}
	for (const FHordeDeath& Death : Sim.GetDeaths())
	{
		if (Death.bFlower && Effects) { Effects->AddFlower(Death.Position); }
	}
	Sim.ClearDeaths();
}

int32 AHordeManager::GetAliveCount() const { return Sim.GetAliveCount(); }
int32 AHordeManager::GetKillCount() const { return Sim.GetKillCount(); }

void AHordeManager::SetFixedPopulation(int32 Count)
{
	FixedPopulation = Count;
	if (Count < 0) { return; }
	if (const AHordeGameMode* GameMode = AHordeGameMode::Get(this))
	{
		if (const AIldriPawn* Ildri = GameMode->GetIldri()) { PlayerPosition = FVector2f(FVector2D(Ildri->GetActorLocation())); }
	}
	Sim.SetPopulation(Count, PlayerPosition);
}

void AHordeManager::SetActorHiddenInGame(bool bNewHidden)
{
	Super::SetActorHiddenInGame(bNewHidden);
	if (Effects) { Effects->SetActorHiddenInGame(bNewHidden); }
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
	if (FixedPopulation >= 0)
	{
		if (Sim.GetAliveCount() != FixedPopulation) { Sim.SetPopulation(FixedPopulation, PlayerPosition); }
	}
	else if (bChase)
	{
		Sim.UpdateSpawning(GameMode->GetRunTime(), PlayerPosition);
	}

	if (bEffectOnAll && bChase)
	{
		for (int32 Index = 0; Index < Sim.Num(); ++Index) { Sim.ApplyEffect(Index, ForcedEffect); }
	}
	Sim.Step(DeltaSeconds, PlayerPosition, bChase);
	HandleDeaths();

	if (bChase)
	{
		const int32 Toucher = Sim.FindTouching(PlayerPosition);
		if (Toucher != INDEX_NONE) { Ildri->TakeHit(Hordespill::EnemyTouchDamage, HordeTo3D(Sim.GetPosition(Toucher), 0.f)); }
	}
	Draw();
	if (Effects)
	{
		for (const FHordeWave& Wave : Sim.GetWaves()) { Effects->AddWave(Wave); }
		Effects->Update(DeltaSeconds, Sim);
	}
	Sim.ClearWaves();
}

void AHordeManager::Draw()
{
	const TArray<FHordeDying>& Dying = Sim.GetDying();
	const int32 NumEnemies = Sim.Num();

	Swap(WasVisible, IsVisible);
	FMemory::Memzero(IsVisible.GetData(), IsVisible.Num());
	int32 UsedSlots = 0;
	for (int32 Index = 0; Index < NumEnemies; ++Index)
	{
		if (Sim.IsAlive(Index)) { UsedSlots = FMath::Max(UsedSlots, Sim.GetState(Index).Slot + 1); }
	}
	for (const FHordeDying& Dead : Dying) { UsedSlots = FMath::Max(UsedSlots, Dead.Slot + 1); }

	// Ta med plassene som var i bruk forrige rute, saa de blir skjult.
	const int32 NumSlots = FMath::Max(UsedSlots, LastUsedSlots);
	LastUsedSlots = UsedSlots;
	if (NumSlots == 0) { return; }

	for (FPart& Part : Parts)
	{
		Swap(Part.Now, Part.Before);
		Part.Now.SetNum(NumSlots * Part.PerSlot, EAllowShrinking::No);
		Part.Before.SetNum(NumSlots * Part.PerSlot, EAllowShrinking::No);
	}

	// Hver fiende skriver bare til sin egen plass, saa dette er trygt i parallell.
	ParallelFor(TEXT("HordePose"), NumEnemies, 128, [this](int32 Index)
	{
		if (!Sim.IsAlive(Index)) { return; }
		const FHordeEnemyState& State = Sim.GetState(Index);
		// Hopp: 70 % av tiden i lufta, resten flatklemt mot bakken.
		constexpr float AirPart = 0.7f;
		FPose Pose;
		Pose.Position = Sim.GetPosition(Index);
		Pose.Facing = State.Facing;
		Pose.Radius = Sim.GetRadius(Index);
		Pose.Phase = State.Phase;
		Pose.Grow = FMath::Min(1.f, 0.2f + State.Age * 4.f);
		if (State.Phase < AirPart)
		{
			const float Air = State.Phase / AirPart;
			const float Arc = 4.f * Air * (1.f - Air);
			const float Effort = 0.35f + 0.65f * FMath::Min(1.f, Sim.GetVelocity(Index).Size() / Hordespill::EnemySpeed);
			Pose.Lift = Arc * 20.f * Effort;
			Pose.Squash = 0.14f * Arc;
		}
		else
		{
			Pose.Lift = 0.f;
			Pose.Squash = -0.2f * FMath::Sin((State.Phase - AirPart) / (1.f - AirPart) * UE_PI);
		}
		if (Sim.GetEffects(Index).Root > 0.f)
		{
			// Fastholdt: nede paa bakken, og den strever litt.
			Pose.Lift = 0.f;
			Pose.Squash = 0.06f * FMath::Sin(State.Age * 24.f);
		}
		Pose.Squash -= 0.3f * State.Flash;
		WriteSlot(State.Slot, Pose);
	});

	for (const FHordeDying& Dead : Dying)
	{
		// Popp opp, og krymp mot slutten.
		const float Time = FMath::Clamp(Dead.Age / FHordeSim::DeathDuration, 0.f, 1.f);
		const float Pop = FMath::Sin(FMath::Min(1.f, Time * 2.5f) * UE_HALF_PI);
		FPose Pose;
		Pose.Position = Dead.Position;
		Pose.Facing = Dead.Facing;
		Pose.Radius = Dead.Radius;
		Pose.Phase = Dead.Phase;
		Pose.Grow = (1.f + 0.3f * Pop) * (1.f - Time * Time * Time);
		Pose.Squash = 0.3f * Pop;
		Pose.Lift = 45.f * Pop;
		WriteSlot(Dead.Slot, Pose);
	}

	for (int32 Slot = 0; Slot < NumSlots; ++Slot)
	{
		if (IsVisible[Slot] && WasVisible[Slot]) { continue; }
		for (FPart& Part : Parts)
		{
			for (int32 Item = Slot * Part.PerSlot; Item < (Slot + 1) * Part.PerSlot; ++Item)
			{
				if (!IsVisible[Slot]) { Part.Now[Item] = HordeHidden; }
				// Ny eller nettopp skjult: ingen bevegelsesvektor.
				Part.Before[Item] = Part.Now[Item];
			}
		}
	}

	// Treffblink. Egen runde, fordi komponentene ikke taaler parallelle kall.
	for (int32 Index = 0; Index < NumEnemies; ++Index)
	{
		if (!Sim.IsAlive(Index)) { continue; }
		// Fargen foerst, for den sender ogsaa forrige blink. Doende beholder fargen til plassen brukes igjen.
		SetTint(Sim.GetState(Index).Slot, Sim.GetEffects(Index));
		SetFlash(Sim.GetState(Index).Slot, Sim.GetState(Index).Flash);
	}
	for (const FHordeDying& Dead : Dying) { SetFlash(Dead.Slot, FMath::Clamp(1.2f - Dead.Age / FHordeSim::DeathDuration, 0.f, 1.f)); }

	for (FPart& Part : Parts)
	{
		if (Part.Mesh->GetStaticMesh()) { Part.Mesh->BatchUpdateInstancesTransforms(0, Part.Now, Part.Before, false, false, true); }
	}
}

FLinearColor AHordeManager::BodyColor(int32 Slot)
{
	return FMath::Lerp(FLinearColor(HordeBodyDark), FLinearColor(HordeBodyLight), FMath::Frac(Slot * 0.618034f));
}

void AHordeManager::SetTint(int32 Slot, const FHordeEffects& On)
{
	const uint8 Tint = static_cast<uint8>((On.Burn > 0.f ? 1 : 0) | (On.Root > 0.f ? 2 : 0) | On.Charges << 2);
	if (SentTint[Slot] == Tint) { return; }
	SentTint[Slot] = Tint;
	float Glow = 0.f;
	const FLinearColor Color = AEffectManager::TintBody(BodyColor(Slot), On.Burn > 0.f, On.Charges, On.Root > 0.f, Glow);
	const float Data[Hordespill::ToonCustomDataFloats] = { Color.R, Color.G, Color.B, SentFlash[Slot] / 255.f, Glow };
	Parts[HordeBody].Mesh->SetCustomData(Slot, MakeArrayView(Data), false);
}

void AHordeManager::SetFlash(int32 Slot, float Flash)
{
	const uint8 Quantized = static_cast<uint8>(FMath::RoundToInt(FMath::Clamp(Flash, 0.f, 1.f) * 255.f));
	if (SentFlash[Slot] == Quantized) { return; }
	SentFlash[Slot] = Quantized;
	// Oeynene blinker ikke, saa blikket holder seg lesbart.
	for (const int32 PartIndex : { static_cast<int32>(HordeBody), static_cast<int32>(HordeHorns) })
	{
		FPart& Part = Parts[PartIndex];
		for (int32 Copy = 0; Copy < Part.PerSlot; ++Copy) { Part.Mesh->SetCustomDataValue(Slot * Part.PerSlot + Copy, 3, Quantized / 255.f, false); }
	}
}

void AHordeManager::WriteSlot(int32 Slot, const FPose& Pose)
{
	IsVisible[Slot] = 1;

	// Maalene under gjelder en fiende med radius EnemyRadius. Grunnformene er 100 cm.
	const double Size = Pose.Radius / Hordespill::EnemyRadius * Pose.Grow;
	const double Tall = 1.0 + Pose.Squash;
	const double Wide = 1.0 - Pose.Squash * 0.5;
	const FVector Stretch(Size * Wide, Size * Wide, Size * Tall);

	const double Swing = FMath::Sin(Pose.Phase * UE_TWO_PI);
	const double Yaw = FMath::Atan2(static_cast<double>(Pose.Facing.Y), static_cast<double>(Pose.Facing.X));
	const FQuat Turn = FQuat(FVector::UpVector, Yaw) * FQuat(FVector::ForwardVector, Swing * 0.09) * FQuat(FVector::RightVector, Swing * 0.07);
	const FVector Base = HordeTo3D(Pose.Position, Pose.Lift);

	// Lav og rund kropp.
	Parts[HordeBody].Now[Slot] = FTransform(Turn, Base + Turn.RotateVector(FVector(0.0, 0.0, 32.0) * Stretch), FVector(0.92, 0.90, 0.68) * Stretch);

	// Skjeve horn: det venstre er langt og bakoverboeyd, det hoeyre kort og stikker mer ut.
	static const FQuat LongHorn = FQuat(FVector::RightVector, -0.45) * FQuat(FVector::ForwardVector, 0.35);
	static const FQuat ShortHorn = FQuat(FVector::RightVector, -0.15) * FQuat(FVector::ForwardVector, -0.75);
	FTransform* HornPair = &Parts[HordeHorns].Now[Slot * 2];
	HornPair[0] = FTransform(Turn * LongHorn, Base + Turn.RotateVector(FVector(-8.0, -23.0, 73.0) * Stretch), FVector(0.22, 0.22, 0.48) * Size);
	HornPair[1] = FTransform(Turn * ShortHorn, Base + Turn.RotateVector(FVector(-2.0, 33.0, 63.0) * Stretch), FVector(0.24, 0.24, 0.32) * Size);

	// Store, skraastilte oeyne hoeyt paa kroppen, saa de synes fra kameraet over.
	static const FQuat LeftEye = FQuat(FVector::ForwardVector, 0.35);
	static const FQuat RightEye = FQuat(FVector::ForwardVector, -0.35);
	FTransform* EyePair = &Parts[HordeEyes].Now[Slot * 2];
	EyePair[0] = FTransform(Turn * LeftEye, Base + Turn.RotateVector(FVector(34.0, -16.0, 48.0) * Stretch), FVector(0.17, 0.17, 0.25) * Stretch);
	EyePair[1] = FTransform(Turn * RightEye, Base + Turn.RotateVector(FVector(34.0, 16.0, 48.0) * Stretch), FVector(0.17, 0.17, 0.25) * Stretch);
}
