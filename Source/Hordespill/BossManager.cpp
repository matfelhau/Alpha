#include "BossManager.h"

#include "AbilityManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "EffectManager.h"
#include "Engine/StaticMesh.h"
#include "Fiender/TrainingSim.h"
#include "GameText.h"
#include "HAL/PlatformTime.h"
#include "HordeGameMode.h"
#include "HordeSim.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"

namespace BossLook
{
	// The Bellwether
	const FColor Wool(0x46, 0x26, 0x40);
	const FColor WoolLight(0x5E, 0x34, 0x52);
	const FColor Leg(0x33, 0x1C, 0x30);
	const FColor Ivory(0xF0, 0xE6, 0xD2);
	const FColor IvoryDark(0xD6, 0xC6, 0xAC);
	const FColor Bronze(0xD9, 0x9A, 0x32);
	const FColor Molten(0xFF, 0xB0, 0x2A);

	// Mother Lantern
	const FColor Night(0x23, 0x1C, 0x3E);
	const FColor NightBlue(0x2E, 0x2C, 0x66);
	const FColor Lilac(0x7C, 0x70, 0xD8);
	const FColor Violet(0xA8, 0x52, 0xFF);
	const FColor Fur(0xEE, 0xE2, 0xD0);

	/** Varslene. Moerk kant under lys farge, saa de synes paa lyst gress. */
	const FColor Danger(0xFF, 0x5A, 0x1E);
	const FColor Warning(0xFF, 0xD0, 0x6A);
	const FColor Under(0x2A, 0x10, 0x26);

	constexpr int32 MaxBalls = 140;
	constexpr int32 MaxCones = 70;
	constexpr int32 MaxCylinders = 40;
	constexpr int32 MaxMarks = 2000;
	constexpr int32 MaxOrbs = 80;
	/** Stolpene langs varslene rager over hodene paa flokken. */
	constexpr double StakeHeight = 190.0;
	constexpr int32 RingParts = 96;
	constexpr float FallDuration = 1.2f;
	constexpr float HoverLift = 80.f;
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);

	FVector Around(double Angle, double Radius, double Z) { return FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Z); }
	FQuat LeanOut(double Angle, double Lean) { return FQuat(FVector(-FMath::Sin(Angle), FMath::Cos(Angle), 0.0), Lean); }
	FVector Ground(const FVector2f& Place, double Z) { return FVector(Place.X, Place.Y, Z); }
	/** Positiv vinkel boeyer framover og ned. */
	FQuat Nod(double Angle) { return FQuat(FVector::RightVector, Angle); }
	/** Positiv vinkel loefter hoeyre side (+Y). */
	FQuat Roll(double Angle) { return FQuat(FVector::ForwardVector, Angle); }
	double Yaw(const FVector2f& Direction) { return FMath::Atan2(static_cast<double>(Direction.Y), static_cast<double>(Direction.X)); }
	float Approach(float Rate, float DeltaSeconds) { return 1.f - FMath::Exp(-Rate * DeltaSeconds); }
}

ABossManager::ABossManager()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	BallMesh = MakeMesh(TEXT("BossKuler"), true);
	ConeMesh = MakeMesh(TEXT("BossKjegler"), true);
	CylinderMesh = MakeMesh(TEXT("BossSylindre"), true);
	MarkMesh = MakeMesh(TEXT("BossVarsler"), false);
	OrbMesh = MakeMesh(TEXT("BossLading"), false);
	BellwetherMesh = MakeMesh(TEXT("BossBellwether"), true);
	LanternMesh = MakeMesh(TEXT("BossMotherLantern"), true);
}

UInstancedStaticMeshComponent* ABossManager::MakeMesh(const TCHAR* Name, bool bShadow)
{
	UInstancedStaticMeshComponent* Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(bShadow);
	Mesh->bDisableCollision = true;
	Mesh->bReceivesDecals = false;
	Mesh->bAffectDistanceFieldLighting = false;
	Mesh->bAffectDynamicIndirectLighting = false;
	Mesh->bVisibleInRayTracing = false;
	return Mesh;
}

void ABossManager::BeginPlay()
{
	Super::BeginPlay();
	SetUp(Balls, BallMesh, TEXT("/Engine/BasicShapes/Sphere.Sphere"), BossLook::MaxBalls, true);
	SetUp(Cones, ConeMesh, TEXT("/Engine/BasicShapes/Cone.Cone"), BossLook::MaxCones, true);
	SetUp(Cylinders, CylinderMesh, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), BossLook::MaxCylinders, true);
	SetUp(Marks, MarkMesh, TEXT("/Engine/BasicShapes/Cube.Cube"), BossLook::MaxMarks, false);
	SetUp(Orbs, OrbMesh, TEXT("/Engine/BasicShapes/Sphere.Sphere"), BossLook::MaxOrbs, false);
	SetUpModel(0, BellwetherMesh, TEXT("Bellwether"));
	SetUpModel(1, LanternMesh, TEXT("MotherLantern"));

	// -HordeBoss=Bellwether eller MotherLantern, og eventuelt ,sekunder: den foerste bossen, til tester og skjermbilder.
	FString Wanted;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeBoss="), Wanted, false))
	{
		TArray<FString> Words;
		Wanted.ParseIntoArray(Words, TEXT(","));
		const float Seconds = Words.Num() > 1 ? FCString::Atof(*Words[1]) : 3.f;
		if (Words.Num() > 0 && Words[0] == TEXT("Bellwether")) { Brain.Force(EHordeKind::Bellwether, Seconds); }
		else if (Words.Num() > 0 && Words[0] == TEXT("MotherLantern")) { Brain.Force(EHordeKind::MotherLantern, Seconds); }
	}
	RunSeed = static_cast<int32>(FPlatformTime::Cycles() & 0x7fffffff);
	Brain.Reset(RunSeed);
}

void ABossManager::SetUp(FPool& Pool, UInstancedStaticMeshComponent* Mesh, const TCHAR* MeshPath, int32 Count, bool bMoves)
{
	if (UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, MeshPath)) { Mesh->SetStaticMesh(Shape); }
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath)) { Mesh->SetMaterial(0, Material); }
	Pool.Mesh = Mesh;
	Pool.bMoves = bMoves;
	Pool.Now.Init(BossLook::Hidden, Count);
	Pool.Before.Init(BossLook::Hidden, Count);
	Pool.Data.Init(0.f, Count * Hordespill::ToonCustomDataFloats);
	Mesh->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Mesh->SetHasPerInstancePrevTransforms(true);
	Mesh->AddInstances(Pool.Now, false, false, false);
}

void ABossManager::SetUpModel(int32 Which, UInstancedStaticMeshComponent* Mesh, const TCHAR* Name)
{
	const FString Package = FString::Printf(TEXT("/Game/Monstre/%s/SM_%s"), Name, Name);
	if (!FPackageName::DoesPackageExist(Package)) { return; }
	UStaticMesh* Model = LoadObject<UStaticMesh>(nullptr, *Package);
	if (!Model) { return; }
	// Beholder modellens egne materialer. De leser fargen, blinket og gloeden fra de samme fem tallene som M_ToonInstanced.
	Mesh->SetStaticMesh(Model);
	FPool& Pool = Models[Which];
	Pool.Mesh = Mesh;
	Pool.Now.Init(BossLook::Hidden, 1);
	Pool.Before.Init(BossLook::Hidden, 1);
	Pool.Data.Init(0.f, Hordespill::ToonCustomDataFloats);
	Mesh->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Mesh->SetHasPerInstancePrevTransforms(true);
	Mesh->AddInstances(Pool.Now, false, false, false);
}

// --- Grensesnitt ---

void ABossManager::SetPartner(ABossManager* InPartner)
{
	Partner = InPartner;
	if (!Partner) { return; }
	Partner->bIsPartner = true;
	Partner->ResetForRun(FHordePlan());
}

const ABossManager& ABossManager::GetLead() const
{
	if (bAlive || !Partner) { return *this; }
	return Partner->bAlive || bPartnerLast ? *Partner : *this;
}

FString ABossManager::GetBossName(EHordeKind Kind) { return Kind == EHordeKind::Bellwether ? GameText::Bellwether : GameText::MotherLantern; }

void ABossManager::ResetForRun(const FHordePlan& Plan, const FTrainingSetup* Training)
{
	if (bIsPartner) { Brain.Repeat(EHordeKind::Count, 0.f); }
	else if (Training) { Brain.Repeat(Training->Boss, 3.f); }
	else if (!Plan.bBosses && Plan.Queue.Num() > 0) { Brain.Line(Plan.Queue, Plan.BossTime, Plan.QueuePause); }
	else if (!Plan.bBosses) { Brain.Repeat(Plan.Boss, Plan.BossTime, true); }
	else { Brain.StopRepeating(); }
	bPair = false;
	bAnyAlive = false;
	bPartnerLast = false;
	if (Partner) { Partner->ResetForRun(Plan); }
	Brain.Reset(++RunSeed);
	Shown = FBossView();
	bAlive = false;
	FallTime = -1.f;
	BossEffects = FHordeEffects();
	Moments.Reset();
	FinalDamage = 0.f;
	SetTimeScale(1.f);
}

void ABossManager::SetTimeScale(float Scale)
{
	if (Scale == TimeScale) { return; }
	TimeScale = Scale;
	UGameplayStatics::SetGlobalTimeDilation(this, Scale);
}

void ABossManager::StepMoments(bool bFellNow)
{
	const bool bWasAny = bAnyAlive;
	bAnyAlive = bAlive || (Partner && Partner->bAlive);
	if (bAnyAlive && !bWasAny)
	{
		bPartnerLast = false;
		Moments.Arrive(Shown.Kind, RunTimeNow, bPair);
	}
	else if (bWasAny && !bAnyAlive)
	{
		bPartnerLast = !bFellNow;
		Moments.Defeat(GetLead().Shown.Kind, RunTimeNow, FinalDamage);
	}
	else { Moments.Step(static_cast<float>(FMath::Min(FApp::GetDeltaTime(), 0.1))); }
	FinalDamage = 0.f;
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AAbilityManager* Abilities = GameMode ? GameMode->GetAbilities() : nullptr;
	SetTimeScale(FMath::Min(Moments.GetTimeScale(), Abilities ? Abilities->GetMoments().GetTimeScale() : 1.f));
}

void ABossManager::BeforeStep(float DeltaSeconds, float RunTime, const FVector2f& Player, bool bChase, FHordeSim& Sim, FEnemyShotSim& Shots, AIldriPawn* Ildri)
{
	RunTimeNow = RunTime;
	const EBossMove Before = Brain.GetView().Move;
	const bool bWasActive = Brain.GetView().IsActive();
	Brain.Step(DeltaSeconds, RunTime, Player, bChase, Sim, Shots, [this, Ildri](float Damage, const FVector2f& From)
	{
		return Ildri && Ildri->TakeHit(Damage, BossLook::Ground(From, 0.0), Brain.GetView().Kind);
	});
	if (Partner)
	{
		const FBossView& Mine = Brain.GetView();
		if (bPair && !bWasActive && Mine.IsActive()) { Partner->Brain.Invite(EnemyKinds::OtherBoss(Mine.Kind), Mine.Round, RunTime, Mine.Position); }
		Partner->BeforeStep(DeltaSeconds, RunTime, Player, bChase, Sim, Shots, Ildri);
		// Neste kamp begynner foerst naar begge er borte.
		if (Partner->Brain.GetView().IsActive()) { Brain.Hold(RunTime); }
	}
	if (Ildri && !bIsPartner) { Ildri->SetCloseUp(GetLead().Shown.Position, Moments.GetCloseUp()); }
	if (!Ildri || !bChase) { return; }
	const FBossView& View = Brain.GetView();
	if (View.Move == Before) { return; }
	// Stampet, og braket naar den stormer i kanten.
	if (Before == EBossMove::Toll) { Ildri->AddCameraKick(0.7f); }
	else if (Before == EBossMove::Charge && View.Move == EBossMove::Pant && View.Length >= BossTuning::StunTime) { Ildri->AddCameraKick(0.6f); }
	else if (View.Move == EBossMove::Broken) { Ildri->AddCameraKick(0.8f); }
	else if (View.Move == EBossMove::Rest) { Ildri->AddCameraKick(0.25f); }
}

bool ABossManager::GetBossBar(FString& OutName, float& OutFraction) const
{
	const ABossManager& Lead = GetLead();
	if (!Lead.bAlive) { return false; }
	OutName = GetBossName(Lead.Shown.Kind);
	OutFraction = Lead.Shown.Health;
	return true;
}

TConstArrayView<float> ABossManager::GetPhaseMarks()
{
	static constexpr float Marks[] = { BossTuning::AngryHealth };
	return MakeArrayView(Marks, UE_ARRAY_COUNT(Marks));
}

float ABossManager::GetAttackNotice(FString& OutName, FName& OutIcon, FVector& OutPlace) const
{
	const float Strength = bAlive ? Shown.GetAttackNotice() : 0.f;
	// Bare ett navn om gangen: det som er tydeligst.
	if (Partner && Partner->bAlive && Partner->Shown.GetAttackNotice() > Strength) { return Partner->GetAttackNotice(OutName, OutIcon, OutPlace); }
	if (Strength <= 0.f) { return 0.f; }
	switch (Shown.Move)
	{
	case EBossMove::Aim: OutName = GameText::HornCharge; OutIcon = TEXT("Charge"); break;
	case EBossMove::Toll: OutName = GameText::BellToll; OutIcon = TEXT("Bell"); break;
	case EBossMove::Fan: OutName = GameText::LanternRings; OutIcon = TEXT("Rings"); break;
	case EBossMove::Spiral: OutName = GameText::LanternSpiral; OutIcon = TEXT("Spiral"); break;
	default: OutName = GameText::BroodCall; OutIcon = TEXT("Moth"); break;
	}
	// Kameraet ser mot +X, saa +Y er hoeyre paa skjermen.
	OutPlace = BossLook::Ground(Shown.Position, 60.0) + FVector(0.0, EnemyKinds::Get(Shown.Kind).Radius + 130.0, 0.0);
	return Strength;
}

float ABossManager::GetAnnouncement(FString& OutText) const
{
	EHordeKind Kind = EHordeKind::Count;
	const float Strength = Brain.GetAnnouncement(Kind);
	if (Strength > 0.f) { OutText = bPair ? GameText::BossesArrive(GetBossName(Kind), GetBossName(EnemyKinds::OtherBoss(Kind))) : GameText::BossArrives(GetBossName(Kind)); }
	return Strength;
}

bool ABossManager::GetBossPlace(EHordeKind& OutKind, FVector2f& OutPosition) const
{
	const ABossManager& Lead = GetLead();
	if (!Lead.bAlive) { return false; }
	OutKind = Lead.Shown.Kind;
	OutPosition = Lead.Shown.Position;
	return true;
}

bool ABossManager::GetNextBoss(FString& OutName, float& OutRunTime) const
{
	EHordeKind Kind = EHordeKind::Count;
	if ((Partner && Partner->bAlive) || !Brain.GetNext(Kind, OutRunTime)) { return false; }
	OutName = GetBossName(Kind);
	return true;
}

TArray<FString> ABossManager::GetDefeatedNames() const
{
	TArray<FString> Names;
	for (const EHordeKind Kind : Brain.GetDefeated()) { Names.Add(GetBossName(Kind)); }
	if (Partner) { Names.Append(Partner->GetDefeatedNames()); }
	return Names;
}

// --- Per rute ---

void ABossManager::Update(float DeltaSeconds, const FHordeSim& Sim)
{
	if (!Balls.Mesh) { return; }
	Clock = FMath::Fmod(Clock + DeltaSeconds, 1000.f);
	if (Partner) { Partner->Update(DeltaSeconds, Sim); }

	const bool bWasAlive = bAlive;
	bAlive = Brain.Observe(Sim);
	if (bAlive)
	{
		if (!bWasAlive)
		{
			Age = 0.f;
			Gait = 0.f;
			FallTime = -1.f;
			Lift = BossLook::HoverLift * 2.f;
			Pose = FPose();
		}
		Shown = Brain.GetView();
		Age += DeltaSeconds;
		Animate(DeltaSeconds, Sim);
	}
	else if (bWasAlive)
	{
		FallTime = 0.f;
		BossEffects = FHordeEffects();
	}
	else if (FallTime >= 0.f)
	{
		FallTime += DeltaSeconds;
		if (FallTime >= BossLook::FallDuration) { FallTime = -1.f; }
	}
	if (!bIsPartner) { StepMoments(bWasAlive && !bAlive); }

	for (FPool* Pool : { &Balls, &Cones, &Cylinders, &Marks, &Orbs, &Models[0], &Models[1] }) { Pool->Used = 0; }
	if (bAlive || FallTime >= 0.f) { DrawBoss(); }
	if (bAlive)
	{
		DrawLane();
		DrawRings();
		DrawCasting();
		DrawBroken();
	}
	const bool bContinues = bWasAlive && (bAlive || FallTime >= 0.f);
	for (FPool* Pool : { &Balls, &Cones, &Cylinders, &Marks, &Orbs, &Models[0], &Models[1] }) { Flush(*Pool, bContinues || FallTime > 0.f); }
}

void ABossManager::Animate(float DeltaSeconds, const FHordeSim& Sim)
{
	using namespace BossLook;
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		if (Sim.GetState(Index).Slot != Shown.Slot || !Sim.IsAlive(Index)) { continue; }
		const FHordeEffects& On = Sim.GetEffects(Index);
		BossEffects = On;
		// Dempet, for den treffes nesten hele tiden.
		Pose.Flash = 0.55f * Sim.GetState(Index).Flash;
		Pose.On = FShownEffects(On);
		break;
	}

	const float Progress = Shown.GetProgress();
	const float Speed = Shown.Velocity.Size();
	const double Grow = FMath::Min(1.0, 0.3 + Age * 1.4);
	double Forward = 0.0;
	double Side = 0.0;
	double Up = 0.0;
	double Squash = 0.0;
	double Rear = 0.0;

	if (Shown.Kind == EHordeKind::Bellwether)
	{
		Gait = FMath::Fmod(Gait + DeltaSeconds * (Speed > 700.f ? 3.4f : Speed / 190.f), 1.f);
		const double Step = FMath::Sin(Gait * UE_DOUBLE_TWO_PI);
		float Head = 0.f;
		float Bell = 0.16f * FMath::Sin(Clock * 3.f);
		float Light = Shown.bAngry ? 1.9f : 1.f;
		switch (Shown.Move)
		{
		case EBossMove::Aim:
			// Senker hodet, skraper med foten, og bjella ringer.
			Head = 0.75f * FMath::Min(1.f, Progress * 2.f);
			Bell = 0.7f * FMath::Sin(Shown.Time * 21.f);
			Light += 2.f * Progress;
			Forward = 0.1 * Progress;
			Side = Shown.bLocked ? 0.03 * FMath::Sin(Clock * 55.0) : 0.0;
			break;
		case EBossMove::Charge:
			Head = 0.7f;
			Bell = -0.8f + 0.2f * FMath::Sin(Clock * 30.f);
			Light += 2.f;
			Up = 30.0 * FMath::Abs(Step);
			Forward = 0.1 * Step;
			break;
		case EBossMove::Pant:
			Head = 0.95f;
			Squash = 0.045 * FMath::Sin(Shown.Time * 13.0);
			Side = 0.05 * FMath::Sin(Shown.Time * 4.0);
			Light *= 0.4f;
			break;
		case EBossMove::Broken:
		{
			// Over paa siden, og opp igjen mot slutten.
			const double Tip = FMath::Clamp(FMath::Min(Shown.Time / 0.35, (Shown.Length - Shown.Time) / 0.45), 0.0, 1.0);
			Side = 1.2 * Tip * Tip + 0.03 * FMath::Sin(Shown.Time * 9.0);
			Up = 85.0 * Tip * Tip;
			Head = 0.9f;
			Light *= 0.3f;
			break;
		}
		case EBossMove::Toll:
		{
			// Reiser seg paa bakbeina, og slaar ned helt til slutt.
			const double Drop = FMath::Clamp((Progress - 0.86) / 0.14, 0.0, 1.0);
			Rear = 0.55 * FMath::Sin(FMath::Min(1.0, Progress / 0.55) * UE_HALF_PI) * (1.0 - Drop * Drop);
			Head = -0.3f;
			Bell = 0.35f * FMath::Sin(Shown.Time * 15.f);
			Light += 3.f * Progress;
			break;
		}
		default:
			Up = 9.0 * FMath::Abs(Step);
			Side = 0.035 * Step;
			break;
		}
		if (Pose.On.bRooted) { Up = 0.0; }
		const float Soft = Approach(14.f, DeltaSeconds);
		Pose.Head += (Head - Pose.Head) * Soft;
		Pose.Bell = Bell;
		Pose.Light += (Light - Pose.Light) * Soft;
	}
	else
	{
		float Height = HoverLift + 16.f * FMath::Sin(Clock * 2.6f);
		float Light = Shown.bAngry ? 1.6f : 1.15f;
		float Flap = 7.f;
		float Spread = 0.42f;
		float Middle = 0.18f;
		switch (Shown.Move)
		{
		case EBossMove::Fan:
		case EBossMove::Spiral:
			// Lykta sveller foer skuddene.
			Light += 1.4f * FMath::Min(1.f, Shown.Time / BossTuning::CastTime);
			Middle = 0.45f;
			Spread = 0.18f;
			Flap = 12.f;
			break;
		case EBossMove::Call:
			Middle = 0.3f + 0.35f * Progress;
			Flap = 20.f;
			Spread = 0.15f;
			break;
		case EBossMove::Descend:
			Height = HoverLift * (1.f - Progress * Progress);
			Light = FMath::Lerp(Light, 0.12f, Progress);
			break;
		case EBossMove::Broken:
			Height = 0.f;
			Light = 0.12f;
			Middle = -0.35f;
			Spread = 0.08f;
			Flap = 3.f;
			break;
		case EBossMove::Rest:
			Height = 0.f;
			Light = 0.12f;
			Middle = -0.2f;
			Spread = 0.05f;
			Flap = 2.f;
			Squash = 0.03 * FMath::Sin(Shown.Time * 4.0) - 0.05;
			break;
		case EBossMove::Rise:
			Height = HoverLift * Progress;
			Flap = 16.f;
			break;
		default: break;
		}
		if (Pose.On.bRooted) { Height *= 0.5f; }
		const float Soft = Approach(10.f, DeltaSeconds);
		Lift += (Height - Lift) * Soft;
		// Egen fase, saa vingene ikke hopper naar takten skifter.
		Gait = FMath::Fmod(Gait + DeltaSeconds * Flap / UE_TWO_PI, 1.f);
		const float Wings = Middle + Spread * FMath::Sin(Gait * UE_TWO_PI);
		Pose.Wings += (Wings - Pose.Wings) * Approach(18.f, DeltaSeconds);
		Pose.Light += (Light - Pose.Light) * Soft;
		Up = Lift;
		// Heller dit hun glir.
		const FVector2f Right(-Shown.Facing.Y, Shown.Facing.X);
		Forward = 0.0004 * (Shown.Velocity.X * Shown.Facing.X + Shown.Velocity.Y * Shown.Facing.Y);
		Side = -0.0005 * (Shown.Velocity.X * Right.X + Shown.Velocity.Y * Right.Y);
		if (Shown.Move == EBossMove::Broken) { Side += 0.45 * FMath::Clamp(FMath::Min(Shown.Time / 0.3, (Shown.Length - Shown.Time) / 0.4), 0.0, 1.0); }
	}

	Squash -= 0.05 * Pose.Flash;
	Pose.Stretch = FVector(Grow * (1.0 - 0.5 * Squash), Grow * (1.0 - 0.5 * Squash), Grow * (1.0 + Squash));
	const FQuat Heading(FVector::UpVector, Yaw(Shown.Facing));
	Pose.Turn = Heading * Nod(Forward - Rear) * Roll(Side);
	Pose.Base = Ground(Shown.Position, Up);
	if (Rear > 0.0)
	{
		// Dreier om bakbeina, saa de blir staaende.
		const FVector Hind(-110.0, 0.0, 0.0);
		Pose.Base += Heading.RotateVector(Hind) - Pose.Turn.RotateVector(Hind);
	}
}

void ABossManager::DrawBoss()
{
	const FPose Standing = Pose;
	if (FallTime >= 0.f)
	{
		using namespace BossLook;
		const double Time = FMath::Clamp(static_cast<double>(FallTime) / FallDuration, 0.0, 1.0);
		const double Tip = FMath::Clamp(Time / 0.55, 0.0, 1.0);
		const double Gone = FMath::Clamp((Time - 0.72) / 0.28, 0.0, 1.0);
		const bool bRam = Shown.Kind == EHordeKind::Bellwether;
		// Velter over paa siden, spretter litt, og krymper bort.
		Pose.Base.Z = Standing.Base.Z * (1.0 - Tip * Tip) + (bRam ? 90.0 : 30.0) * Tip + 26.0 * FMath::Sin(FMath::Clamp((Time - 0.55) / 0.17, 0.0, 1.0) * UE_DOUBLE_PI);
		Pose.Turn = Standing.Turn * (bRam ? Roll(1.35 * Tip * Tip) : FQuat(FVector::UpVector, 3.5 * Tip) * Nod(0.5 * Tip));
		Pose.Stretch = Standing.Stretch * (1.0 - Gone * Gone);
		Pose.Flash = static_cast<float>(0.35 * FMath::Max(1.0 - Time * 4.0, 0.0) + 0.8 * Gone);
		Pose.Head = FMath::Lerp(Standing.Head, 0.9f, static_cast<float>(Tip));
		Pose.Wings = FMath::Lerp(Standing.Wings, 0.9f, static_cast<float>(Tip));
		Pose.Light = Standing.Light * static_cast<float>(1.0 - Tip) + 3.f * static_cast<float>(Gone);
	}
	const int32 Which = Shown.Kind == EHordeKind::Bellwether ? 0 : 1;
	if (Models[Which].Mesh) { DrawModel(Which); }
	else if (Which == 0) { DrawBellwether(); }
	else { DrawLantern(); }
	Pose = Standing;
	if (FallTime >= 0.f) { DrawFall(); }
}

void ABossManager::Part(FPool& Pool, const FPose& Stance, const FVector& Place, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float Glow)
{
	// Strekket er likt i X og Y, saa det kan legges paa delene hver for seg.
	Push(Pool, Stance.Base + Stance.Turn.RotateVector(Place * Stance.Stretch), Diameter * Stance.Stretch, Stance.Turn * Rotation, Color, Stance.Flash, Glow);
}

void ABossManager::DrawModel(int32 Which)
{
	// Modellen vender mot +X med foettene i origo, i full stoerrelse. Hvit er dens egne farger.
	float Glow = 0.f;
	const FLinearColor Tint = AEffectManager::TintBody(FLinearColor::White, Pose.On, Glow);
	// Bjella og de andre lysende delene blir sterkere mens bossen sikter, saa angrepet varsles paa selve figuren ogsaa.
	Glow = FMath::Max(Glow, FMath::Clamp((Pose.Light - 1.f) * 0.2f, 0.f, 0.6f));
	if (Which == 0)
	{
		Push(Models[Which], Pose.Base, Pose.Stretch * 100.0, Pose.Turn * BossLook::Nod(0.12 * Pose.Head), Tint, Pose.Flash, Glow);
		return;
	}
	// Mother Lantern er nesten flat. Hun holder vingene mot kameraet, som ser mot +X, og dreier bare litt mot spilleren, saa hun aldri ses fra kanten.
	const double Heading = BossLook::Yaw(Shown.Facing);
	const double Turned = UE_DOUBLE_PI - 0.8 * FMath::Sin(Heading);
	const FQuat Turn = FQuat(FVector::UpVector, Turned) * FQuat(FVector::UpVector, -Heading) * Pose.Turn * BossLook::Nod(-0.3);
	// Vingeslagene: spennet blir smalere naar vingene er oppe.
	const FVector Flap(1.0, FMath::Cos(FMath::Clamp(static_cast<double>(Pose.Wings) * 1.2, -1.0, 1.0)), 1.0);
	Push(Models[Which], Pose.Base, Pose.Stretch * Flap * 100.0, Turn, Tint, Pose.Flash, Glow);
}

void ABossManager::DrawBellwether()
{
	using namespace BossLook;
	float Glow = 0.f;
	auto Tinted = [this, &Glow](const FColor& Base) { return AEffectManager::TintBody(FLinearColor(Base), Pose.On, Glow); };
	const FLinearColor WoolColor = Tinted(Wool);
	const FLinearColor WoolLightColor = Tinted(WoolLight);
	const FLinearColor LegColor = Tinted(Leg);
	const FLinearColor IvoryColor(Ivory);
	const FLinearColor IvoryDarkColor(IvoryDark);
	const FLinearColor GoldColor(Bronze);
	const FLinearColor LightColor(Molten);
	const FQuat Flat = FQuat::Identity;

	// Ulla: to store klumper, og kroeller rundt som gir en ujevn kant.
	Part(Balls, Pose, FVector(45.0, 0.0, 200.0), FVector(260.0, 270.0, 240.0), Flat, WoolColor, Glow);
	Part(Balls, Pose, FVector(-85.0, 0.0, 185.0), FVector(240.0, 235.0, 215.0), Flat, WoolColor, Glow);
	for (int32 Curl = 0; Curl < 18; ++Curl)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Curl / 9.0 + (Curl < 9 ? 0.0 : 0.35);
		const bool bTop = Curl >= 9;
		const FVector Place(-22.0 + FMath::Cos(Angle) * (bTop ? 115.0 : 158.0), FMath::Sin(Angle) * (bTop ? 82.0 : 112.0), bTop ? 275.0 : 190.0);
		const double Size = (bTop ? 104.0 : 112.0) + 16.0 * FMath::Sin(Curl * 2.3);
		Part(Balls, Pose, Place, FVector(Size), Flat, Curl % 2 == 0 ? WoolLightColor : WoolColor, Glow);
	}
	Part(Balls, Pose, FVector(-215.0, 0.0, 200.0), FVector(80.0, 62.0, 62.0), Nod(0.5), WoolLightColor, Glow);

	// Beina. Diagonale par gaar sammen, og i galopp gaar for- og bakbein hver for seg.
	const bool bGallop = Shown.Move == EBossMove::Charge;
	const bool bMoving = Shown.Velocity.SizeSquared() > 900.f && !Pose.On.bRooted;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const bool bFront = Index < 2;
		const bool bLeft = Index % 2 == 0;
		const double Offset = bGallop ? (bFront ? 0.0 : 0.45) : (bFront == bLeft ? 0.0 : 0.5);
		const double Phase = (Gait + Offset) * UE_DOUBLE_TWO_PI;
		double Swing = bMoving ? FMath::Sin(Phase) * (bGallop ? 0.75 : 0.35) : 0.0;
		// Skraper i bakken mens den sikter.
		if (Shown.Move == EBossMove::Aim && Index == 0) { Swing = 0.45 * FMath::Sin(Shown.Time * 14.0); }
		const FQuat Bend = Nod(Swing);
		const FVector Hip(bFront ? 95.0 : -115.0, bLeft ? -78.0 : 78.0, 125.0);
		Part(Cylinders, Pose, Hip + Bend.RotateVector(FVector(0.0, 0.0, -55.0)), FVector(54.0, 54.0, 120.0), Bend, LegColor, Glow);
		Part(Cylinders, Pose, Hip + Bend.RotateVector(FVector(0.0, 0.0, -82.0)), FVector(64.0, 64.0, 16.0), Bend, GoldColor, 0.25f);
		Part(Cones, Pose, Hip + Bend.RotateVector(FVector(6.0, 0.0, -102.0)), FVector(84.0, 76.0, 46.0), Bend, GoldColor, 0.15f);
	}

	// Hodet dreier om nakken.
	const FVector Neck(142.0, 0.0, 280.0);
	const FQuat Look = Nod(0.35 + Pose.Head);
	auto HeadPart = [&](FPool& Pool, const FVector& Place, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float PartGlow)
	{
		Part(Pool, Pose, Neck + Look.RotateVector(Place), Diameter, Look * Rotation, Color, PartGlow);
	};
	HeadPart(Balls, FVector(0.0, 0.0, 5.0), FVector(150.0, 150.0, 140.0), Flat, WoolLightColor, Glow);
	HeadPart(Balls, FVector(74.0, 0.0, 6.0), FVector(130.0, 108.0, 108.0), Flat, IvoryColor, 0.05f);
	HeadPart(Balls, FVector(136.0, 0.0, -12.0), FVector(112.0, 64.0, 66.0), Flat, IvoryColor, 0.05f);
	HeadPart(Balls, FVector(186.0, 0.0, -8.0), FVector(20.0, 40.0, 26.0), Flat, LegColor, 0.f);
	HeadPart(Cones, FVector(98.0, 0.0, 52.0), FVector(18.0, 30.0, 96.0), Nod(1.75), GoldColor, 0.4f);
	for (const double Side : { -1.0, 1.0 })
	{
		HeadPart(Balls, FVector(112.0, 42.0 * Side, 22.0), FVector(38.0, 18.0, 24.0), FQuat(FVector::UpVector, -0.45 * Side), LightColor, 1.6f + 0.6f * Pose.Light);
		// Hornene: en spiral bak, ned og fram igjen, smalere og lenger ut mot tuppen.
		constexpr int32 HornParts = 20;
		for (int32 Index = 0; Index < HornParts; ++Index)
		{
			const double Along = static_cast<double>(Index) / (HornParts - 1);
			const double Angle = -0.25 + Along * 5.9;
			const double Radius = 112.0 - 66.0 * Along;
			const FVector Place(18.0 - FMath::Sin(Angle) * Radius, Side * (62.0 + 128.0 * FMath::Sin(Along * 1.5)), -6.0 + FMath::Cos(Angle) * Radius);
			const bool bBand = Index == 4 || Index == 12;
			HeadPart(Balls, Place, FVector((92.0 - 58.0 * Along) * (bBand ? 1.1 : 1.0)), Flat, bBand ? GoldColor : (Index % 4 == 1 ? IvoryDarkColor : IvoryColor), bBand ? 0.3f : 0.05f);
		}
	}

	// Bjella henger foran brystet og svinger fram og tilbake.
	const FVector Hook(208.0, 0.0, 212.0);
	const FQuat Swing = Nod(-0.15 - Pose.Bell * 0.8) * Roll(Pose.Bell * 0.4);
	auto BellPart = [&](FPool& Pool, const FVector& Place, const FVector& Diameter, const FLinearColor& Color, float PartGlow)
	{
		Part(Pool, Pose, Hook + Swing.RotateVector(Place), Diameter, Swing, Color, PartGlow);
	};
	BellPart(Balls, FVector(0.0, 0.0, 2.0), FVector(34.0, 34.0, 34.0), GoldColor, 0.2f);
	BellPart(Balls, FVector(0.0, 0.0, -42.0), FVector(92.0, 92.0, 80.0), GoldColor, 0.2f);
	BellPart(Cylinders, FVector(0.0, 0.0, -68.0), FVector(98.0, 98.0, 56.0), GoldColor, 0.2f);
	BellPart(Cylinders, FVector(0.0, 0.0, -100.0), FVector(124.0, 124.0, 16.0), GoldColor, 0.3f);
	BellPart(Cylinders, FVector(0.0, 0.0, -106.0), FVector(104.0, 104.0, 12.0), LightColor, 0.8f + 0.8f * Pose.Light);
	BellPart(Balls, FVector(0.0, 0.0, -116.0), FVector(36.0), GoldColor, 0.3f);
	// Sprekkene gloer, og det blir flere av dem under halvt liv.
	const int32 Cracks = Shown.bAngry ? 7 : 3;
	for (int32 Crack = 0; Crack < Cracks; ++Crack)
	{
		const double Angle = (Crack - (Cracks - 1) * 0.5) * 0.5;
		const FVector Place = Around(Angle, 47.0, -62.0 + 12.0 * FMath::Sin(Crack * 2.7));
		Part(Cones, Pose, Hook + Swing.RotateVector(Place), FVector(12.0, 15.0, 66.0), Swing * FQuat(FVector::UpVector, Angle) * Roll(0.45 * FMath::Sin(Crack * 4.1)), LightColor, 1.f + 0.8f * Pose.Light);
	}
}

void ABossManager::DrawLantern()
{
	using namespace BossLook;
	float Glow = 0.f;
	auto Tinted = [this, &Glow](const FColor& Base) { return AEffectManager::TintBody(FLinearColor(Base), Pose.On, Glow); };
	const FLinearColor NightColor = Tinted(Night);
	const FLinearColor BlueColor = Tinted(NightBlue);
	const FLinearColor LilacColor = Tinted(Lilac);
	const FLinearColor FurColor(Fur);
	const FLinearColor GoldColor(Hordespill::Gold);
	const FLinearColor VioletColor(Violet);
	const FQuat Flat = FQuat::Identity;
	const float Shine = 0.15f + 1.2f * Pose.Light;

	// Lykta er bakkroppen, med gullspiler og en spiss nederst.
	const double Swell = 1.0 + 0.05 * Pose.Light + 0.03 * FMath::Sin(Clock * 6.0);
	const FVector Belly(-15.0, 0.0, 118.0);
	Part(Balls, Pose, Belly, FVector(126.0 * Swell, 126.0 * Swell, 172.0), Flat, FMath::Lerp(BlueColor, VioletColor, FMath::Clamp(0.35f + 0.5f * Pose.Light, 0.f, 1.f)), Shine);
	Part(Cones, Pose, FVector(-15.0, 0.0, 26.0), FVector(52.0, 52.0, 54.0), Nod(UE_DOUBLE_PI), GoldColor, 0.3f);
	Part(Cones, Pose, FVector(-15.0, 0.0, 192.0), FVector(120.0, 120.0, 70.0), Flat, NightColor, Glow);
	for (int32 Rib = 0; Rib < 6; ++Rib)
	{
		const double Angle = UE_DOUBLE_TWO_PI * (Rib + 0.5) / 6.0;
		Part(Balls, Pose, Belly + Around(Angle, 60.0 * Swell, 8.0), FVector(12.0, 14.0, 150.0), LeanOut(Angle, 0.06), GoldColor, 0.25f);
	}

	// Overkropp, pelskrage og hodet med lys maske.
	Part(Balls, Pose, FVector(0.0, 0.0, 240.0), FVector(76.0, 80.0, 120.0), Nod(0.1), NightColor, Glow);
	for (int32 Tuft = 0; Tuft < 11; ++Tuft)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Tuft / 11.0;
		Part(Balls, Pose, FVector(0.0, 0.0, 282.0) + Around(Angle, 46.0, 7.0 * FMath::Sin(Tuft * 2.0)), FVector(58.0, 46.0, 44.0), FQuat(FVector::UpVector, Angle) * Nod(0.5), FurColor, 0.1f);
	}
	Part(Balls, Pose, FVector(16.0, 0.0, 332.0), FVector(64.0, 60.0, 72.0), Flat, NightColor, Glow);
	Part(Balls, Pose, FVector(30.0, 0.0, 330.0), FVector(50.0, 50.0, 62.0), Flat, FurColor, 0.15f);
	Part(Cones, Pose, FVector(48.0, 0.0, 306.0), FVector(26.0, 26.0, 46.0), Nod(2.5), FurColor, 0.15f);
	for (const double Side : { -1.0, 1.0 })
	{
		Part(Balls, Pose, FVector(52.0, 15.0 * Side, 334.0), FVector(10.0, 17.0, 14.0), Roll(0.4 * Side), VioletColor, 2.2f);
		Part(Cones, Pose, FVector(14.0, 18.0 * Side, 376.0), FVector(12.0, 12.0, 46.0), Roll(-0.35 * Side), GoldColor, 0.4f);
		// Fjaeraktige foelehorn, ut og framover.
		constexpr int32 FeatherParts = 6;
		for (int32 Index = 0; Index < FeatherParts; ++Index)
		{
			const double Along = static_cast<double>(Index) / (FeatherParts - 1);
			const FVector Place(18.0 + 34.0 * Along, Side * (18.0 + 82.0 * Along * Along + 20.0 * Along), 366.0 + 118.0 * Along - 34.0 * Along * Along);
			Part(Balls, Pose, Place, FVector(12.0, 34.0 - 14.0 * Along, 40.0), Roll(-Side * (0.35 + 0.7 * Along)), Index % 2 == 0 ? FurColor : LilacColor, 0.15f);
		}
		// Tynne bein som henger, og boeyes ut naar hun lander.
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const double Folded = FMath::Clamp(1.0 - Pose.Base.Z / HoverLift, 0.0, 1.0);
			const FQuat Bend = Nod(Index == 0 ? -0.35 : 0.35) * Roll(Side * (0.35 + 0.65 * Folded));
			const FVector Hip(Index == 0 ? 34.0 : -40.0, 40.0 * Side, 214.0);
			Part(Cylinders, Pose, Hip + Bend.RotateVector(FVector(0.0, 0.0, -80.0)), FVector(17.0, 17.0, 160.0), Bend, NightColor, Glow);
			Part(Balls, Pose, Hip + Bend.RotateVector(FVector(0.0, 0.0, -82.0)), FVector(26.0), Flat, GoldColor, 0.3f);
			Part(Cones, Pose, Hip + Bend.RotateVector(FVector(0.0, 0.0, -176.0)), FVector(17.0, 17.0, 46.0), Bend * Nod(UE_DOUBLE_PI), GoldColor, 0.3f);
		}
		// Vingene: flate skiver som er vippet framover, saa oeynene paa dem ses fra kameraet.
		const FQuat Upper = Roll(Side * Pose.Wings) * Nod(0.6);
		const FQuat Lower = Roll(Side * (Pose.Wings * 0.7 - 0.12)) * Nod(0.75);
		const FVector Hinge(-22.0, 26.0 * Side, 268.0);
		auto WingPart = [&](const FQuat& Wing, const FVector& Place, const FVector& Diameter, double Turned, const FLinearColor& Color, float PartGlow)
		{
			Part(Balls, Pose, Hinge + Wing.RotateVector(FVector(Place.X, Place.Y * Side, Place.Z)), Diameter, Wing * FQuat(FVector::UpVector, Turned * Side), Color, PartGlow);
		};
		// Hvert lag ligger litt over det forrige. Det underste er gullkanten.
		WingPart(Upper, FVector(-35.0, 178.0, -3.0), FVector(214.0, 372.0, 8.0), 0.3, GoldColor, 0.2f);
		WingPart(Upper, FVector(-35.0, 176.0, 0.0), FVector(198.0, 354.0, 14.0), 0.3, NightColor, Glow);
		WingPart(Upper, FVector(-90.0, 288.0, 0.0), FVector(120.0, 190.0, 14.0), 0.75, NightColor, Glow);
		WingPart(Upper, FVector(-10.0, 226.0, 5.0), FVector(104.0, 196.0, 14.0), 0.35, LilacColor, 0.2f);
		WingPart(Upper, FVector(-48.0, 214.0, 9.0), FVector(100.0, 112.0, 16.0), 0.0, VioletColor, 0.3f + 0.9f * Pose.Light);
		WingPart(Upper, FVector(-48.0, 214.0, 14.0), FVector(50.0, 66.0, 18.0), 0.0, NightColor, 0.f);
		WingPart(Lower, FVector(112.0, 118.0, -9.0), FVector(236.0, 184.0, 8.0), -0.5, GoldColor, 0.2f);
		WingPart(Lower, FVector(112.0, 116.0, -6.0), FVector(222.0, 168.0, 12.0), -0.5, BlueColor, Glow);
		WingPart(Lower, FVector(138.0, 132.0, -1.0), FVector(70.0, 62.0, 14.0), 0.0, VioletColor, 0.3f + 0.7f * Pose.Light);
		WingPart(Lower, FVector(138.0, 132.0, 3.0), FVector(34.0, 32.0, 16.0), 0.0, NightColor, 0.f);
		WingPart(Lower, FVector(236.0, 176.0, -6.0), FVector(150.0, 42.0, 10.0), 0.5, LilacColor, 0.2f);
	}
}

void ABossManager::DrawFall()
{
	using namespace BossLook;
	// En ring av skaar flyr ut i det den faller, og en til naar den forsvinner.
	const bool bRam = Shown.Kind == EHordeKind::Bellwether;
	const double Time = static_cast<double>(FallTime) / FallDuration;
	const FVector Center = Ground(Shown.Position, 0.0);
	for (int32 Burst = 0; Burst < 2; ++Burst)
	{
		const double Local = (Time - 0.62 * Burst) / 0.38;
		if (Local <= 0.0 || Local >= 1.0) { continue; }
		const double Out = 1.0 - FMath::Square(1.0 - Local);
		constexpr int32 Shards = 22;
		for (int32 Index = 0; Index < Shards; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * (Index + 0.5 * Burst) / Shards;
			const double Reach = (180.0 + (Index % 3) * 70.0 + 90.0 * Burst) * (0.4 + 1.1 * Out);
			const double Size = (Index % 2 == 0 ? 46.0 : 30.0) * (1.0 - Local);
			const FVector Place = Center + Around(Angle, Reach, 60.0 + 260.0 * Out * (1.0 - Out) * (1.0 + 0.4 * (Index % 3)));
			Push(Marks, Place, FVector(Size, Size, Size * 1.8), LeanOut(Angle, 6.0 * Local), FLinearColor(Index % 2 == 0 ? (bRam ? Molten : Violet) : Hordespill::Cream), 0.f, 1.8f);
		}
	}
}

// --- Varsler ---

void ABossManager::DrawLane()
{
	using namespace BossLook;
	if (Shown.Move != EBossMove::Aim && Shown.Move != EBossMove::Charge) { return; }
	const bool bGo = Shown.Move == EBossMove::Charge || Shown.bLocked;
	const float Filled = Shown.Move == EBossMove::Charge ? 1.f : FMath::Clamp(Shown.Time / FMath::Max(0.1f, Shown.Length - BossTuning::LockTime), 0.f, 1.f);
	const FVector Along = Ground(Shown.LaneDirection, 0.0);
	const FVector Aside(-Along.Y, Along.X, 0.0);
	const FQuat Turn(FVector::UpVector, Yaw(Shown.LaneDirection));
	const FVector Start = Ground(Shown.LaneStart, 0.0);
	// Den stopper med midten i enden, saa kroppen naar litt lenger.
	const double Reach = Shown.LaneLength + BossTuning::LaneBody;
	const double Passed = Shown.Move == EBossMove::Charge ? FVector::DotProduct(Ground(Shown.Position, 0.0) - Start, Along) : 0.0;
	// Ikke hvitt: det blandes med maskene paa Skitterne.
	const FLinearColor Color(bGo ? Danger : Warning);
	const FLinearColor Dark(Under);
	const float Glow = bGo ? 2.f : 1.2f;
	const double Wide = bGo ? 26.0 : 16.0;
	constexpr double HalfLane = BossTuning::LaneHalf;

	int32 Dash = 0;
	for (double Far = 60.0; Far < Reach * Filled; Far += 90.0)
	{
		const bool bStake = Dash++ % 3 == 0;
		if (Far < Passed) { continue; }
		for (const double Side : { -1.0, 1.0 })
		{
			const FVector Place = Start + Along * Far + Aside * (HalfLane * Side);
			Push(Marks, Place + FVector(0.0, 0.0, 22.0), FVector(92.0, Wide + 18.0, 20.0), Turn, Dark, 0.f, 0.f);
			Push(Marks, Place + FVector(0.0, 0.0, 34.0), FVector(92.0, Wide, 16.0), Turn, Color, 0.f, Glow);
			if (bStake) { DrawStake(Place, Color, Glow); }
		}
	}
	// Vinkler som loeper i retningen den kommer.
	const double Flow = FMath::Frac(static_cast<double>(Clock) * (bGo ? 3.0 : 1.2)) * 260.0;
	for (double Far = 200.0 + Flow; Far < Reach * Filled; Far += 260.0)
	{
		if (Far < Passed) { continue; }
		for (const double Side : { -1.0, 1.0 })
		{
			const FQuat Slant = FQuat(FVector::UpVector, Yaw(Shown.LaneDirection) + 2.35 * Side);
			const FVector Place = Start + Along * Far + Aside * (44.0 * Side);
			Push(Marks, Place + FVector(0.0, 0.0, 20.0), FVector(142.0, 40.0, 16.0), Slant, Dark, 0.f, 0.f);
			Push(Marks, Place + FVector(0.0, 0.0, 30.0), FVector(130.0, 22.0, 14.0), Slant, Color, 0.f, Glow);
		}
	}
}

void ABossManager::DrawStake(const FVector& Place, const FLinearColor& Color, float Glow)
{
	Push(Marks, Place + FVector(0.0, 0.0, BossLook::StakeHeight * 0.5), FVector(16.0, 16.0, BossLook::StakeHeight), FQuat::Identity, Color, 0.f, Glow);
}

void ABossManager::DrawArc(const FBossRing& Ring, float Radius, float Width, float Tall, const FColor& Color, float Glow, int32 Skip)
{
	using namespace BossLook;
	const FVector Center = Ground(Ring.Center, 0.0);
	const FLinearColor Bright(Color);
	const FLinearColor Dark(Under);
	const double Length = UE_DOUBLE_TWO_PI * Radius / RingParts * 1.1;
	for (int32 Index = 0; Index < RingParts; Index += Skip)
	{
		// Delene ligger fast i forhold til aapningen, saa kanten staar akkurat der skaden begynner.
		const float Angle = Ring.GapAngle + UE_TWO_PI * (static_cast<float>(Index) + 0.5f) / static_cast<float>(RingParts);
		if (Ring.IsGap(Angle)) { continue; }
		const FQuat Turn(FVector::UpVector, Angle);
		const FVector Place = Center + Around(Angle, Radius, 0.0);
		Push(Marks, Place + FVector(0.0, 0.0, 18.0), FVector(Width + 26.0, Length, 24.0), Turn, Dark, 0.f, 0.f);
		Push(Marks, Place + FVector(0.0, 0.0, 28.0 + Tall * 0.5), FVector(Width, Length, Tall), Turn, Bright, 0.f, Glow);
	}
}

void ABossManager::DrawCircle(const FVector2f& Center, float Radius, float Width, int32 Parts, const FColor& Color, float Glow)
{
	using namespace BossLook;
	const double Length = UE_DOUBLE_TWO_PI * Radius / Parts * 0.62;
	for (int32 Index = 0; Index < Parts; ++Index)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Index / Parts + Clock * 0.5;
		const FQuat Turn(FVector::UpVector, Angle);
		const FVector Place = Ground(Center, 0.0) + Around(Angle, Radius, 0.0);
		Push(Marks, Place + FVector(0.0, 0.0, 18.0), FVector(Width + 16.0, Length + 12.0, 16.0), Turn, FLinearColor(Under), 0.f, 0.f);
		Push(Marks, Place + FVector(0.0, 0.0, 29.0), FVector(Width, Length, 14.0), Turn, FLinearColor(Color), 0.f, Glow);
	}
}

void ABossManager::DrawRings()
{
	using namespace BossLook;
	/** Stolper paa hver side av aapningen. Grindene viser veien ut paa lang avstand. */
	auto Posts = [this](const FBossRing& Ring, float Radius, double Tall)
	{
		for (int32 Post = 0; Post < 4; ++Post)
		{
			const double Angle = Ring.GapAngle + (Post < 2 ? 0.0 : UE_DOUBLE_PI) + (Post % 2 == 0 ? 1.0 : -1.0) * FBossRing::GapHalf;
			Push(Marks, Ground(Ring.Center, 0.0) + Around(Angle, Radius, 20.0 + Tall * 0.5), FVector(30.0, 30.0, Tall), FQuat(FVector::UpVector, Angle), FLinearColor(Hordespill::Cream), 0.f, 1.6f);
		}
	};

	if (Shown.Move == EBossMove::Toll)
	{
		// Tynne buer viser der ringen kommer og hvor den er aapen.
		for (int32 Which = 0; Which < Shown.Count; ++Which)
		{
			FBossRing Ring;
			Ring.Center = Shown.Position;
			Ring.GapAngle = Which == 0 ? Shown.Angle : Shown.SecondAngle;
			for (int32 Arc = 0; Arc < 3; ++Arc)
			{
				const float Radius = 320.f + 290.f * static_cast<float>(Arc) + 145.f * static_cast<float>(Which);
				if (Shown.GetProgress() * 1.6f < static_cast<float>(Arc) * 0.3f) { continue; }
				DrawArc(Ring, Radius, 12.f, 10.f, Which == 0 ? Warning : Violet, 0.9f, 1);
				if (Which == 0) { Posts(Ring, Radius, 60.0); }
			}
			// Ytterkanten staar fra foerste stund, saa hele omraadet er synlig.
			if (Which == 0)
			{
				DrawArc(Ring, FBossRing::MaxRadius, 26.f, 20.f, Warning, 1.6f, 1);
				Posts(Ring, FBossRing::MaxRadius, StakeHeight + 40.0);
				for (int32 Index = 0; Index < RingParts; Index += 4)
				{
					const float Angle = Ring.GapAngle + UE_TWO_PI * (static_cast<float>(Index) + 0.5f) / static_cast<float>(RingParts);
					if (!Ring.IsGap(Angle)) { DrawStake(Ground(Ring.Center, 0.0) + Around(Angle, FBossRing::MaxRadius, 0.0), FLinearColor(Warning), 1.6f); }
				}
			}
		}
	}
	for (const FBossRing& Ring : Brain.GetRings())
	{
		const bool bSecond = Ring.Delay > 0.f;
		if (bSecond)
		{
			for (int32 Arc = 0; Arc < 3; ++Arc) { DrawArc(Ring, 465.f + 290.f * static_cast<float>(Arc), 12.f, 10.f, Violet, 0.9f, 2); }
			continue;
		}
		// Synker mot slutten, men er like bred helt til den er borte.
		const float Left = FMath::Clamp((FBossRing::MaxRadius - Ring.Radius) / 140.f, 0.2f, 1.f);
		DrawArc(Ring, Ring.Radius, 2.f * FBossRing::HalfBand, 58.f * Left, Danger, 1.6f, 1);
		DrawArc(Ring, Ring.Radius + 6.f, 18.f, 78.f * Left, Hordespill::Yellow, 2.2f, 1);
		Posts(Ring, Ring.Radius, 120.0 * Left);
	}
}

void ABossManager::DrawBroken()
{
	using namespace BossLook;
	if (Shown.Move != EBossMove::Broken) { return; }
	const double Shows = FMath::Clamp(FMath::Min(Shown.Time / 0.3, (Shown.Length - Shown.Time) / 0.3), 0.0, 1.0);
	const FVector Center = Ground(Shown.Position, Shown.Kind == EHordeKind::Bellwether ? 330.0 : 300.0);
	constexpr int32 Stars = 5;
	for (int32 Index = 0; Index < Stars; ++Index)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Index / Stars + 3.5 * Shown.Time;
		Push(Orbs, Center + Around(Angle, 130.0, 14.0 * FMath::Sin(2.0 * Angle)), FVector(34.0 * Shows), FQuat::Identity, FLinearColor(Warning), 0.f, 1.6f);
	}
}

void ABossManager::DrawCasting()
{
	using namespace BossLook;
	if (Shown.Kind != EHordeKind::MotherLantern) { return; }
	const FVector Center = Ground(Shown.Position, 0.0);
	const FLinearColor VioletColor(Violet);
	const FLinearColor CreamColor(Hordespill::Cream);
	constexpr double OrbHeight = 60.0;

	switch (Shown.Move)
	{
	case EBossMove::Fan:
	{
		if (Shown.ShotsLeft <= 0) { break; }
		// Kulene vokser fram der de skal skytes fra, saa aapningen er synlig i god tid.
		const float Wait = Shown.NextShot > BossTuning::CastTime + 0.01f ? Shown.Interval : BossTuning::CastTime;
		const double Ready = FMath::Clamp(1.0 - (Shown.NextShot - Shown.Time) / Wait, 0.0, 1.0);
		const double Arc = UE_DOUBLE_TWO_PI - 2.0 * Shown.GapHalf;
		for (int32 Orb = 0; Orb < Shown.Count; ++Orb)
		{
			const double Angle = Shown.Angle + Shown.GapHalf + Arc * Orb / (Shown.Count - 1);
			Push(Orbs, Center + Around(Angle, BossTuning::OrbStart, OrbHeight), FVector(2.0 * BossTuning::OrbRadius * Ready), FQuat::Identity, VioletColor, 0.f, 1.f + static_cast<float>(Ready));
		}
		// To lyse streker paa bakken rammer inn veien ut.
		for (const double Side : { -1.0, 1.0 })
		{
			const double Angle = Shown.Angle + Shown.GapHalf * Side;
			for (int32 Dash = 0; Dash < 6; ++Dash)
			{
				const double Far = 230.0 + 85.0 * Dash;
				if (Far > 230.0 + 700.0 * Ready) { break; }
				Push(Marks, Center + Around(Angle, Far, 18.0), FVector(72.0, 30.0, 14.0), FQuat(FVector::UpVector, Angle), FLinearColor(Under), 0.f, 0.f);
				Push(Marks, Center + Around(Angle, Far, 28.0), FVector(60.0, 15.0, 14.0), FQuat(FVector::UpVector, Angle), CreamColor, 0.f, 1.4f);
			}
		}
		break;
	}
	case EBossMove::Spiral:
	{
		if (Shown.ShotsLeft <= 0) { break; }
		const double Ready = FMath::Clamp(static_cast<double>(Shown.Time) / BossTuning::CastTime, 0.0, 1.0);
		const double Turned = Shown.Angle + Shown.Spin * FMath::Max(0.f, Shown.Time - BossTuning::CastTime);
		for (int32 Arm = 0; Arm < Shown.Count; ++Arm)
		{
			const double Angle = Turned + UE_DOUBLE_TWO_PI * Arm / Shown.Count;
			Push(Orbs, Center + Around(Angle, BossTuning::OrbStart, OrbHeight), FVector(2.4 * BossTuning::OrbRadius * Ready), FQuat::Identity, VioletColor, 0.f, 2.f);
			// Halen peker motsatt av dreiningen.
			for (int32 Tail = 1; Tail <= 3; ++Tail)
			{
				Push(Orbs, Center + Around(Angle - FMath::Sign(Shown.Spin) * 0.13 * Tail, BossTuning::OrbStart, OrbHeight), FVector((44.0 - 11.0 * Tail) * Ready), FQuat::Identity, FLinearColor(Lilac), 0.f, 1.f);
			}
		}
		break;
	}
	case EBossMove::Call:
		for (int32 Index = 0; Index < Shown.Count; ++Index)
		{
			const FVector2f Place = Shown.GetCallPoint(Index);
			DrawCircle(Place, 20.f + 36.f * Shown.GetProgress(), 10.f, 8, Violet, 1.4f);
			Push(Orbs, Ground(Place, 20.0 + 40.0 * Shown.GetProgress()), FVector(46.0 * Shown.GetProgress()), FQuat::Identity, VioletColor, 0.f, 1.6f);
		}
		break;
	case EBossMove::Descend: DrawCircle(Shown.Position, 330.f - 110.f * Shown.GetProgress(), 20.f, 24, Violet, 1.8f); break;
	// Lyst og rolig: naa er det trygt aa gaa inntil.
	case EBossMove::Rest: DrawCircle(Shown.Position, 220.f, 16.f, 24, Hordespill::Cream, 1.f); break;
	default: DrawCircle(Shown.Position, 170.f, 6.f, 9, Lilac, 0.6f); break;
	}
}

// --- Pooler ---

void ABossManager::Push(FPool& Pool, const FVector& Location, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float Flash, float Glow)
{
	if (Pool.Used >= Pool.Now.Num()) { return; }
	// Grunnformene er 100 cm.
	Pool.Now[Pool.Used] = FTransform(Rotation, Location, Diameter / 100.0);
	float* Values = &Pool.Data[Pool.Used * Hordespill::ToonCustomDataFloats];
	Values[0] = Color.R;
	Values[1] = Color.G;
	Values[2] = Color.B;
	Values[3] = FMath::Clamp(Flash, 0.f, 1.f);
	Values[4] = Glow;
	++Pool.Used;
}

void ABossManager::Flush(FPool& Pool, bool bContinues)
{
	if (!Pool.Mesh || (Pool.Used == 0 && Pool.LastUsed == 0)) { return; }
	for (int32 Index = Pool.Used; Index < Pool.LastUsed; ++Index) { Pool.Now[Index] = BossLook::Hidden; }
	// Nye og skjulte deler skal ikke ha bevegelsesvektor.
	const int32 Kept = Pool.bMoves && bContinues ? FMath::Min(Pool.Used, Pool.LastUsed) : 0;
	for (int32 Index = Kept; Index < Pool.Now.Num(); ++Index) { Pool.Before[Index] = Pool.Now[Index]; }
	Pool.LastUsed = Pool.Used;
	Pool.Mesh->BatchUpdateInstancesTransforms(0, Pool.Now, Pool.Before, false, false, true);
	if (Pool.Used > 0)
	{
		Pool.Mesh->SetCustomData(0, Pool.Used - 1, TConstArrayView<float>(Pool.Data.GetData(), Pool.Used * Hordespill::ToonCustomDataFloats), false);
	}
	Pool.Before = Pool.Now;
}
