#include "BlazeManager.h"

#include "../AbilityManager.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../IldriPawn.h"
#include "../Meadow/MeadowManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"

namespace BlazeLook
{
	constexpr float FlameTime = 0.7f;
	constexpr float FlameStep = 55.f;
	constexpr int32 MaxFlames = 48;
	constexpr int32 FlameParts = 3;
	constexpr float BlastTime = 0.4f;
	constexpr int32 BlastParts = 7;
	constexpr int32 MaxParts = MaxFlames * (FlameParts + 1) + FFlashpointSettings::MaxBlasts * (BlastParts + 2);
	constexpr float DashKick = 0.25f;
	constexpr float BlastKick = 0.08f;
}

ABlazeManager::ABlazeManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	BallMesh = FInstancePool::Make(*this, TEXT("BrannKuler"));
	ConeMesh = FInstancePool::Make(*this, TEXT("BrannKjegler"));
}

void ABlazeManager::BeginPlay()
{
	Super::BeginPlay();
	Balls.SetUp(BallMesh, TEXT("/Engine/BasicShapes/Sphere.Sphere"), BlazeLook::MaxParts);
	Cones.SetUp(ConeMesh, TEXT("/Engine/BasicShapes/Cone.Cone"), BlazeLook::MaxParts);
	Flames.Reserve(BlazeLook::MaxFlames);
	Blasts.Reserve(FFlashpointSettings::MaxBlasts);
}

void ABlazeManager::ResetForRun()
{
	Flashpoint.Reset();
	Flames.Reset();
	Blasts.Reset();
	bDashing = false;
}

void ABlazeManager::Dash()
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	if (!Ildri) { return; }
	Ildri->Dash(DashSettings.Distance, DashSettings.Time);
	Ildri->AddCameraKick(BlazeLook::DashKick);
	LastPlace = FVector2f(FVector2D(Ildri->GetActorLocation()));
	Passed.Init(false, FHordeSim::MaxSlots);
	bDashing = true;
}

bool ABlazeManager::HasBurning(int32 Count) const
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Horde) { return false; }
	const FHordeSim& Sim = Horde->GetSim();
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		if (Sim.HasEffect(Index, EHordeEffect::Burning) && Sim.IsAlive(Index) && --Count <= 0) { return true; }
	}
	return false;
}

bool ABlazeManager::Ignite(const FVector2f& Center, EHordeDamage Source)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Horde) { return false; }
	BlastSource = Source;
	Burning.Reset();
	const FHordeSim& Sim = Horde->GetSim();
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		if (Sim.HasEffect(Index, EHordeEffect::Burning) && Sim.IsAlive(Index)) { Burning.Add(Sim.GetPosition(Index)); }
	}
	return Flashpoint.Begin(Center, Burning);
}

void ABlazeManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Ildri || !Horde) { return; }
	if (!bLinked)
	{
		// Etter evnene, saa et trykk virker i samme bilde.
		bLinked = true;
		AddTickPrerequisiteActor(Ildri);
		AddTickPrerequisiteActor(Horde);
		if (GameMode->GetAbilities()) { AddTickPrerequisiteActor(GameMode->GetAbilities()); }
	}
	Clock = FMath::Fmod(Clock + DeltaSeconds, 1000.f);
	if (!Ildri->IsAlive() || GameMode->IsRunOver())
	{
		Flashpoint.Reset();
		bDashing = false;
	}

	const FUpgradeFactors& Factors = GameMode->GetFactors();
	const FVector2f Place = FVector2f(FVector2D(Ildri->GetActorLocation()));
	if (bDashing)
	{
		const FVector2f Start = LastPlace;
		const FVector2f Along = Place - Start;
		const float Length = Along.Size();
		const float Radius = DashSettings.Radius * Factors.Area;
		// Sirkelen dekker strekket, og bare de som staar inntil det, blir truffet.
		const FVector2f Middle = Start + Along * 0.5f;
		Horde->HitInCircle(FVector(Middle.X, Middle.Y, 0.0), Radius + Length * 0.5f, DashSettings.Damage * Factors.Damage, 0.f, EHordeEffect::Burning, Passed,
			[&](const FVector2f& Offset, float EnemyRadius) { return IsNearSegment(Offset + Along * 0.5f, Along, Radius + EnemyRadius); }, [](const FHordeHit&) {}, EHordeDamage::Trail);
		const int32 Steps = FMath::CeilToInt32(Length / BlazeLook::FlameStep);
		for (int32 Step = 0; Step < Steps && Flames.Num() < BlazeLook::MaxFlames; ++Step) { Flames.Add({ Start + Along * ((Step + 0.5f) / Steps), Radius, 0.f }); }
		if (AMeadowManager* Meadow = GameMode->GetMeadow()) { Meadow->Strike(Place, Radius, EHordeEffect::Burning, AMeadowManager::AbilityHeat); }
		LastPlace = Place;
		// Spilleren flyttes foer dette, saa den siste biten er alt tatt med.
		bDashing = Ildri->IsDashing();
	}
	Flashpoint.Step(DeltaSeconds, [&](const FVector2f& Position, TBitArray<>& Struck)
	{
		const float Radius = Flashpoint.GetRadius() * Factors.Area;
		// Uten Burning, ellers ville hver eksplosjon gjort klart til den neste.
		Horde->HitInCircle(FVector(Position.X, Position.Y, 0.0), Radius, Flashpoint.GetDamage() * Factors.Damage, Flashpoint.GetSettings().Knockback, EHordeEffect::None, Struck, [](const FHordeHit&) {}, BlastSource);
		if (Blasts.Num() < FFlashpointSettings::MaxBlasts) { Blasts.Add({ Position, Radius, 0.f }); }
		Ildri->AddCameraKick(BlazeLook::BlastKick);
	});

	Balls.Begin();
	Cones.Begin();
	DrawFlames();
	DrawBlasts();
	Balls.Flush();
	Cones.Flush();
	auto Grow = [DeltaSeconds](TArray<FLook>& Looks, float Time)
	{
		for (int32 Index = Looks.Num() - 1; Index >= 0; --Index)
		{
			Looks[Index].Age += DeltaSeconds;
			if (Looks[Index].Age >= Time) { Looks.RemoveAtSwap(Index, EAllowShrinking::No); }
		}
	};
	Grow(Flames, BlazeLook::FlameTime);
	Grow(Blasts, BlazeLook::BlastTime);
}

void ABlazeManager::DrawFlames()
{
	using namespace ElementLook;
	const FLinearColor Outer = FMath::Lerp(FLinearColor(Hordespill::Red), FLinearColor(Hordespill::Orange), 0.6f);
	const FLinearColor Inner(Hordespill::Yellow);
	for (const FLook& Flame : Flames)
	{
		const double Fade = 1.0 - Flame.Age / BlazeLook::FlameTime;
		const FVector Ground(Flame.Center.X, Flame.Center.Y, 0.0);
		const double Seed = FMath::Frac(Flame.Center.X * 0.0137f + Flame.Center.Y * 0.0213f) * UE_DOUBLE_TWO_PI;
		Balls.Push(Ground + FVector(0.0, 0.0, 2.0), FVector(Flame.Radius * 1.7 * Fade, Flame.Radius * 1.7 * Fade, 8.0), FQuat::Identity, Outer, 0.6f);
		for (int32 Part = 0; Part < BlazeLook::FlameParts; ++Part)
		{
			const double Angle = Seed + UE_DOUBLE_TWO_PI * Part / BlazeLook::FlameParts;
			const double Tall = (120.0 + 40.0 * FMath::Sin(Clock * 21.0 + Seed + Part * 2.0)) * Fade;
			Cones.Push(Ground + Around(Angle, Flame.Radius * 0.45, Tall * 0.5), FVector(48.0 * Fade, 48.0 * Fade, Tall), LeanOut(Angle, 0.2), Part == 0 ? Inner : Outer, 1.7f);
		}
	}
}

void ABlazeManager::DrawBlasts()
{
	using namespace ElementLook;
	const FLinearColor Outer = FMath::Lerp(FLinearColor(Hordespill::Red), FLinearColor(Hordespill::Orange), 0.5f);
	const FLinearColor Inner(Hordespill::Yellow);
	const FLinearColor Core(Hordespill::Cream);
	for (const FLook& Blast : Blasts)
	{
		const double Time = Blast.Age / BlazeLook::BlastTime;
		const double Out = 1.0 - FMath::Cube(1.0 - Time);
		const double Fade = 1.0 - Time * Time;
		const FVector Ground(Blast.Center.X, Blast.Center.Y, 0.0);
		const double Turn = Blast.Center.X * 0.013 + Blast.Center.Y * 0.021;
		const double Flash = FMath::Max(0.0, 1.0 - Time * 2.2);
		if (Flash > 0.0) { Balls.Push(Ground + FVector(0.0, 0.0, 45.0), FVector(Blast.Radius * (0.5 + 0.7 * Out) * Flash), FQuat::Identity, Core, 2.6f); }
		// Flat glo som viser rekkevidden.
		Balls.Push(Ground + FVector(0.0, 0.0, 2.0), FVector(Blast.Radius * 2.0 * Out, Blast.Radius * 2.0 * Out, 8.0 * Fade), FQuat::Identity, Outer, 0.9f);
		for (int32 Part = 0; Part < BlazeLook::BlastParts; ++Part)
		{
			const double Angle = Turn + UE_DOUBLE_TWO_PI * Part / BlazeLook::BlastParts;
			const double Tall = (95.0 + 30.0 * (Part % 2)) * Fade;
			Cones.Push(Ground + Around(Angle, Blast.Radius * Out * 0.75, Tall * 0.45), FVector(44.0 * Fade, 44.0 * Fade, Tall), LeanOut(Angle, 0.75), Part % 2 == 0 ? Outer : Inner, 1.9f);
		}
	}
}
