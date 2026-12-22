#include "FireballManager.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "HordeGameMode.h"
#include "HordeManager.h"
#include "HordeRoster.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Meadow/MeadowManager.h"

namespace FireballLook
{
	constexpr float Knockback = 320.f;
	constexpr float HitKick = 0.05f;
	constexpr float KillKick = 0.16f;

	/** Naermere enn dette siktes det fra kroppen i stedet for haanden. */
	constexpr float CloseRange = 160.f;

	constexpr float BallRadius = 32.f;
	constexpr int32 TailBlobs = 3;
	constexpr int32 PuffRingBlobs = 8;
	constexpr int32 MaxBlobs =
		FFireballSim::MaxBalls * (3 + TailBlobs) + FFireballSim::MaxPuffs * (1 + PuffRingBlobs) + FFireballSim::MaxSparks;

	constexpr float OuterGlow = 1.2f;
	constexpr float InnerGlow = 1.7f;
	constexpr float CoreGlow = 2.4f;

	/** Candela. */
	constexpr float LightBase = 10.f;
	constexpr float LightHitBoost = 22.f;

	FFireballSettings MakeSettings()
	{
		FFireballSettings Settings;
		Settings.Speed = Hordespill::FireballSpeed;
		Settings.Range = Hordespill::FireballRange;
		return Settings;
	}

	FLinearColor RedOrange()
	{
		return FMath::Lerp(FLinearColor(Hordespill::Red), FLinearColor(Hordespill::Orange), 0.55f);
	}

	/** Kremhvit -> gul -> oransje -> roed. */
	FLinearColor FireRamp(float Alpha)
	{
		const float T = FMath::Clamp(Alpha, 0.f, 1.f) * 3.f;
		if (T < 1.f) { return FMath::Lerp(FLinearColor(Hordespill::Cream), FLinearColor(Hordespill::Yellow), T); }
		if (T < 2.f) { return FMath::Lerp(FLinearColor(Hordespill::Yellow), FLinearColor(Hordespill::Orange), T - 1.f); }
		return FMath::Lerp(FLinearColor(Hordespill::Orange), FLinearColor(Hordespill::Red), T - 2.f);
	}

	FTransform HiddenTransform() { return FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector); }
}

AFireballManager::AFireballManager()
	: Sim(FireballLook::MakeSettings())
{
	PrimaryActorTick.bCanEverTick = true;

	Blobs = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Blobs"));
	SetRootComponent(Blobs);
	Blobs->SetMobility(EComponentMobility::Movable);
	Blobs->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Blobs->SetGenerateOverlapEvents(false);
	Blobs->SetCanEverAffectNavigation(false);
	Blobs->SetCastShadow(false);
	Blobs->bDisableCollision = true;
	Blobs->bReceivesDecals = false;
	Blobs->bAffectDistanceFieldLighting = false;
	Blobs->bAffectDynamicIndirectLighting = false;

	FireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FireLight"));
	FireLight->SetupAttachment(Blobs);
	FireLight->SetMobility(EComponentMobility::Movable);
	FireLight->IntensityUnits = ELightUnits::Candelas;
	FireLight->Intensity = 0.f;
	FireLight->LightColor = Hordespill::Orange;
	FireLight->AttenuationRadius = 480.f;
	FireLight->CastShadows = false;
}

void AFireballManager::BeginPlay()
{
	Super::BeginPlay();

	if (UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
	{
		Blobs->SetStaticMesh(Sphere);
	}
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath))
	{
		Blobs->SetMaterial(0, Material);
	}

	// Fast pool: alle instansene lages en gang, ubrukte har skala 0.
	BlobTransforms.Init(FireballLook::HiddenTransform(), FireballLook::MaxBlobs);
	BlobData.Init(0.f, FireballLook::MaxBlobs * Hordespill::ToonCustomDataFloats);
	Blobs->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Blobs->ClearInstances();
	Blobs->AddInstances(BlobTransforms, false, false, false);
}

void AFireballManager::ResetForRun()
{
	Sim.Reset();
	LightLevel = 0.f;
	LightPulse = 0.f;
	FireLight->SetIntensity(0.f);
	DrawAll();
}

void AFireballManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	LinkTickOrder(Ildri, Horde);

	const bool bFighting = Ildri && Horde && Ildri->IsAlive() && !GameMode->IsRunOver();
	if (!bFighting) { Sim.FadeOutBalls(); }

	const EHordeEffect Effect = Ildri ? EffectFor(Ildri->GetElement()) : EHordeEffect::None;
	const FUpgradeFactors Factors = GameMode ? GameMode->GetFactors() : FUpgradeFactors();
	SizeFactor = Factors.Area;
	if (bFighting) { Sim.Steer(DeltaSeconds, MagnetRules::ShotTurn, [Horde](const FVector& From, FVector& OutTarget) { return Horde->FindMagnet(From, MagnetRules::ShotRange, OutTarget); }); }
	const FFireballStepResult Result = Sim.Step(DeltaSeconds, [GameMode, Horde, Effect, &Factors](const FVector& Start, const FVector& End)
	{
		FFireballHit Out;
		if (Horde)
		{
			const FHordeHit Hit = Horde->HitAlongSegment(Start, End, Hordespill::FireballRadius * Factors.Area, Hordespill::FireballDamage * Factors.Damage, FireballLook::Knockback, Effect);
			Out.bHit = Hit.bHit;
			Out.bKilled = Hit.bKilled;
			Out.Location = Hit.Location;
			if (Hit.bHit) { AMeadowManager::HitGrass(*GameMode, Hit.Location, Effect); }
		}
		return Out;
	});

	if (Ildri && Result.Hits > 0)
	{
		Ildri->AddCameraKick(Result.Kills > 0 ? FireballLook::KillKick : FireballLook::HitKick);
	}
	// Etter flyttingen, saa en ny kule vises i haanden foerst.
	if (bFighting && UHordeSelection::HasAbility(this, TEXT("Fireball"))) { TryShoot(DeltaSeconds, Factors.AttackSpeed, *Ildri, *Horde); }

	UpdateLight(DeltaSeconds, Result);
	DrawAll();
}

void AFireballManager::LinkTickOrder(AIldriPawn* Ildri, AHordeManager* Horde)
{
	// Etter begge, saa haand og fiender er der de tegnes.
	if (Ildri && LinkedIldri.Get() != Ildri)
	{
		AddTickPrerequisiteActor(Ildri);
		LinkedIldri = Ildri;
	}
	if (Horde && LinkedHorde.Get() != Horde)
	{
		AddTickPrerequisiteActor(Horde);
		LinkedHorde = Horde;
	}
}

void AFireballManager::TryShoot(float DeltaSeconds, float AttackSpeed, AIldriPawn& Ildri, const AHordeManager& Horde)
{
	const FVector Body = Ildri.GetActorLocation();
	FVector Target = FVector::ZeroVector;
	FVector TargetVelocity = FVector::ZeroVector;
	const bool bHasTarget = Horde.FindNearest(Body, Hordespill::FireballRange, Target, TargetVelocity);
	const bool bShoot = Sim.TickTrigger(DeltaSeconds * AttackSpeed, bHasTarget);
	Ildri.SetTimeToCast(bHasTarget ? Sim.GetCooldown() / AttackSpeed : 100.f);
	if (!bShoot) { return; }

	const FVector Muzzle = Ildri.GetMuzzleLocation();
	const FFireballSettings& Settings = Sim.GetSettings();
	const bool bClose = FVector::DistSquaredXY(Body, Target) < FMath::Square(FireballLook::CloseRange);
	const FVector AimFrom = bClose ? Body : Muzzle;
	const FVector AimPoint = FFireballSim::PredictAimPoint(AimFrom, Target, TargetVelocity, Settings.Speed, Settings.MaxLeadTime);

	FVector Direction = (AimPoint - AimFrom).GetSafeNormal2D();
	if (Direction.IsNearlyZero()) { Direction = Ildri.GetActorForwardVector().GetSafeNormal2D(); }
	if (Sim.Fire(Muzzle, Direction, Body)) { Ildri.NotifyCast(Direction); }
}

void AFireballManager::UpdateLight(float DeltaSeconds, const FFireballStepResult& Result)
{
	FVector Center = FVector::ZeroVector;
	int32 Count = 0;
	for (const FFireball& Ball : Sim.GetBalls())
	{
		if (Ball.bActive && !Ball.bFading) { Center += Ball.Position; ++Count; }
	}

	const bool bWasDark = LightLevel + LightPulse < 0.02f;
	LightPulse *= FMath::Exp(-9.f * DeltaSeconds);
	if (Result.Hits > 0) { LightPulse = FMath::Max(LightPulse, Result.Kills > 0 ? 1.f : 0.35f); }
	LightLevel = FMath::Lerp(Count > 0 ? 1.f : 0.f, LightLevel, FMath::Exp(-8.f * DeltaSeconds));

	if (Result.Hits > 0 || Count > 0)
	{
		const FVector Goal = (Result.Hits > 0 ? Result.LastHitLocation : Center / double(Count)) + FVector(0.0, 0.0, 60.0);
		// Glir mykt, men hopper naar lyset likevel er slukket.
		const double Alpha = bWasDark ? 1.0 : 1.0 - FMath::Exp(-14.0 * double(DeltaSeconds));
		FireLight->SetWorldLocation(FMath::Lerp(FireLight->GetComponentLocation(), Goal, Alpha));
	}
	const float Intensity = LightLevel * FireballLook::LightBase + LightPulse * FireballLook::LightHitBoost;
	FireLight->SetIntensity(Intensity < 0.1f ? 0.f : Intensity);
}

void AFireballManager::DrawAll()
{
	// Kan kalles foer BeginPlay har laget poolen.
	if (BlobTransforms.Num() == 0) { return; }

	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const FVector CameraLocation = Camera ? Camera->GetCameraLocation() : FVector(-1000.0, 0.0, 1500.0);

	UsedBlobs = 0;
	DrawBalls(CameraLocation);
	DrawPuffs(CameraLocation);
	DrawSparks();

	for (int32 Index = UsedBlobs; Index < LastUsedBlobs; ++Index) { BlobTransforms[Index] = FireballLook::HiddenTransform(); }
	const int32 Changed = FMath::Max(UsedBlobs, LastUsedBlobs);
	LastUsedBlobs = UsedBlobs;
	if (Changed == 0) { return; }

	Blobs->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(BlobTransforms.GetData(), Changed), false, false, true);
	if (UsedBlobs > 0)
	{
		Blobs->SetCustomData(0, UsedBlobs - 1, TConstArrayView<float>(BlobData.GetData(), UsedBlobs * Hordespill::ToonCustomDataFloats), false);
	}
}

void AFireballManager::DrawBalls(const FVector& CameraLocation)
{
	using namespace FireballLook;
	const FLinearColor Outer = RedOrange();
	const FLinearColor Tail = FMath::Lerp(Outer, FLinearColor(Hordespill::Red), 0.6f);
	const FLinearColor Inner(Hordespill::Yellow);
	const FLinearColor Core(Hordespill::Cream);

	for (const FFireball& Ball : Sim.GetBalls())
	{
		if (!Ball.bActive) { continue; }
		// Vokser ut av haanden, krymper naar den doer ut.
		const float Grow = FMath::Min(1.f, 0.5f + Ball.Age / 0.1f);
		const float Flicker = 1.f + 0.08f * FMath::Sin(Ball.Age * 47.f + Ball.Phase);
		const float Radius = BallRadius * SizeFactor * Grow * Ball.Fade;
		const FQuat Rotation = FRotationMatrix::MakeFromX(Ball.Direction).ToQuat();
		const FVector Side(-Ball.Direction.Y, Ball.Direction.X, 0.0);
		// Materialet er ugjennomsiktig: lagene skyves mot kamera saa de ses som ringer i hverandre.
		const FVector ToCamera = (CameraLocation - Ball.Position).GetSafeNormal();

		const float OuterSize = 2.f * Radius * Flicker;
		PushBlob(Ball.Position, FVector(OuterSize * 1.15f, OuterSize, OuterSize), Rotation, Outer, OuterGlow);
		PushBall(Ball.Position + (ToCamera * 0.55f + Ball.Direction * 0.1f) * Radius, Radius * 0.68f, Inner, InnerGlow);
		PushBall(Ball.Position + (ToCamera * 0.98f + Ball.Direction * 0.18f) * Radius, Radius * 0.37f, Core, CoreGlow);

		const float TailLength = FMath::Min(1.f, Ball.Age / 0.08f);
		for (int32 Index = 1; Index <= TailBlobs; ++Index)
		{
			const float Step = static_cast<float>(Index);
			const float Wave = FMath::Sin(Ball.Age * 38.f + Ball.Phase - Step * 1.3f);
			const float Size = 2.f * Radius * (0.86f - 0.21f * Step) * (1.f + 0.18f * Wave);
			const FVector Location = Ball.Position
				- Ball.Direction * (Radius * 0.85f * Step * TailLength)
				+ Side * (Radius * 0.1f * Step * Wave);
			PushBlob(Location, FVector(Size * 1.7f, Size, Size), Rotation, FMath::Lerp(Outer, Tail, Step / TailBlobs), OuterGlow);
		}
	}
}

void AFireballManager::DrawPuffs(const FVector& CameraLocation)
{
	using namespace FireballLook;
	for (const FFirePuff& Puff : Sim.GetPuffs())
	{
		if (!Puff.IsAlive()) { continue; }
		const float T = Puff.Age / Puff.Life;
		const float Out = 1.f - FMath::Square(1.f - T);
		const FVector ToCamera = (CameraLocation - Puff.Position).GetSafeNormal();

		// Lys kjerne som smeller opp og forsvinner foerst.
		const float CoreScale = FMath::Max(0.f, 1.f - T * 1.6f);
		if (CoreScale > 0.f)
		{
			PushBall(Puff.Position + ToCamera * Puff.Size, Puff.Size * CoreScale, FireRamp(T * 1.2f), CoreGlow, FMath::Max(0.f, 1.f - T * 5.f));
		}

		// Ildring av smaa blaffer som sprer seg og krymper.
		const float RingRadius = Puff.Size * (0.6f + 1.3f * Out);
		for (int32 Index = 0; Index < PuffRingBlobs; ++Index)
		{
			const float Angle = Puff.Phase + UE_TWO_PI * Index / PuffRingBlobs;
			const float Uneven = 1.f + 0.25f * FMath::Sin(Puff.Phase * 3.f + Index * 2.4f);
			const FVector Offset(FMath::Cos(Angle) * RingRadius * Uneven, FMath::Sin(Angle) * RingRadius * Uneven, Puff.Size * 0.5f * Out);
			PushBall(Puff.Position + Offset, Puff.Size * 0.36f * (1.f - T) * Uneven, FireRamp(0.3f + 0.7f * T), InnerGlow);
		}
	}
}

void AFireballManager::DrawSparks()
{
	using namespace FireballLook;
	for (const FFireSpark& Spark : Sim.GetSparks())
	{
		if (!Spark.IsAlive()) { continue; }
		const float T = Spark.Age / Spark.Life;
		const float Size = Spark.Size * (1.f - T * T);
		const float Speed = static_cast<float>(Spark.Velocity.Size());
		// Strekkes i fartsretningen.
		const float Length = Size * (1.f + FMath::Min(3.f, Speed / 260.f));
		const FQuat Rotation = Speed > 1.f ? FRotationMatrix::MakeFromX(Spark.Velocity).ToQuat() : FQuat::Identity;
		PushBlob(Spark.Position, FVector(Length, Size, Size), Rotation, FireRamp(0.15f + 0.85f * T), InnerGlow);
	}
}

void AFireballManager::PushBlob(const FVector& Location, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float Glow, float Blink)
{
	if (UsedBlobs >= BlobTransforms.Num()) { return; }
	// Kulemeshen er 100 cm i diameter.
	BlobTransforms[UsedBlobs] = FTransform(Rotation, Location, Diameter / 100.0);
	float* Data = &BlobData[UsedBlobs * Hordespill::ToonCustomDataFloats];
	Data[0] = Color.R;
	Data[1] = Color.G;
	Data[2] = Color.B;
	Data[3] = Blink;
	Data[4] = Glow;
	++UsedBlobs;
}

void AFireballManager::PushBall(const FVector& Location, float Radius, const FLinearColor& Color, float Glow, float Blink)
{
	PushBlob(Location, FVector(2.0 * Radius), FQuat::Identity, Color, Glow, Blink);
}
