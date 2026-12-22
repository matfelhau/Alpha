#include "EffectManager.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "HordespillTypes.h"

namespace EffectLook
{
	constexpr int32 MaxWaves = 16;
	constexpr int32 WaveParts = 36;
	constexpr float WaveTime = 0.38f;
	constexpr int32 Petals = 5;

	// Med full horde faar hver fiende faerre deler. Fargen paa kroppen viser fortsatt effekten.
	constexpr int32 ManyEnemies = 500;
	constexpr int32 MaxBalls = 9000;
	constexpr int32 MaxCones = 8000;
}

AEffectManager::AEffectManager()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	BallMesh = FInstancePool::Make(*this, TEXT("EffektKuler"));
	ConeMesh = FInstancePool::Make(*this, TEXT("EffektKjegler"));
}

void AEffectManager::BeginPlay()
{
	Super::BeginPlay();
	Balls.SetUp(BallMesh, TEXT("/Engine/BasicShapes/Sphere.Sphere"), EffectLook::MaxBalls);
	Cones.SetUp(ConeMesh, TEXT("/Engine/BasicShapes/Cone.Cone"), EffectLook::MaxCones);
	Waves.Reserve(EffectLook::MaxWaves);
}

void AEffectManager::ResetForRun()
{
	Flowers.Reset();
	Waves.Reset();
}

void AEffectManager::AddWave(const FHordeWave& Wave)
{
	// Fullt: den eldste er nesten borte uansett.
	if (Waves.Num() >= EffectLook::MaxWaves) { Waves.RemoveAt(0, EAllowShrinking::No); }
	Waves.Add({ Wave, 0.f });
}

void AEffectManager::Update(float DeltaSeconds, const FHordeSim& Horde)
{
	if (!Balls.IsSetUp()) { return; }
	Clock = FMath::Fmod(Clock + DeltaSeconds, 1000.f);
	Flowers.Step(DeltaSeconds);

	Balls.Begin();
	Cones.Begin();
	DrawWaves();
	DrawFlowers();
	DrawEnemies(Horde);
	Balls.Flush();
	Cones.Flush();

	// Eldes etter tegningen, saa en ny boelge vises fra starten.
	for (int32 Index = Waves.Num() - 1; Index >= 0; --Index)
	{
		Waves[Index].Age += DeltaSeconds;
		if (Waves[Index].Age >= EffectLook::WaveTime) { Waves.RemoveAt(Index, EAllowShrinking::No); }
	}
}

FLinearColor AEffectManager::TintBody(const FLinearColor& Base, bool bBurning, int32 Charges, bool bRooted, float& OutGlow)
{
	FLinearColor Color = Base;
	OutGlow = 0.f;
	if (bRooted)
	{
		Color = FMath::Lerp(Color, FLinearColor(ElementLook::Leaf), 0.6f);
		OutGlow = 0.15f;
	}
	if (Charges > 0)
	{
		const float Loaded = static_cast<float>(Charges) / ElementEffects::MaxCharges;
		Color = FMath::Lerp(Color, FLinearColor(ElementLook::Pink), 0.15f + 0.65f * Loaded);
		OutGlow = FMath::Max(OutGlow, 0.8f * Loaded);
	}
	if (bBurning)
	{
		Color = FMath::Lerp(Color, FLinearColor(Hordespill::Red), 0.7f);
		OutGlow = FMath::Max(OutGlow, 0.5f);
	}
	return Color;
}

void AEffectManager::DrawEnemies(const FHordeSim& Horde)
{
	using namespace EffectLook;
	using namespace ElementLook;
	const FLinearColor FlameOuter = FMath::Lerp(FLinearColor(Hordespill::Red), FLinearColor(Hordespill::Orange), 0.6f);
	const FLinearColor FlameInner(Hordespill::Yellow);
	const FLinearColor LeafColor(Leaf);
	const FLinearColor LeafLightColor(LeafLight);
	const FLinearColor BudColor(Coral);
	const FLinearColor CreamColor(Hordespill::Cream);
	const FLinearColor PinkColor(Pink);
	const FLinearColor LemonColor(Lemon);
	const bool bMany = Horde.GetAliveCount() > ManyEnemies;
	const int32 Flames = bMany ? 1 : 3;
	const int32 Vines = bMany ? 3 : 6;

	for (int32 Index = 0; Index < Horde.Num(); ++Index)
	{
		if (!Horde.IsAlive(Index)) { continue; }
		const FHordeEffects& On = Horde.GetEffects(Index);
		if (On.Burn <= 0.f && On.Charges == 0 && On.Root <= 0.f) { continue; }

		const FHordeEnemyState& State = Horde.GetState(Index);
		const FVector2f& Flat = Horde.GetPosition(Index);
		const FVector Ground(Flat.X, Flat.Y, 0.0);
		const double Size = Horde.GetRadius(Index) / Hordespill::EnemyRadius;
		const double Phase = State.Variation * UE_DOUBLE_TWO_PI;

		if (On.Burn > 0.f)
		{
			// Flammene krymper den siste biten, saa man ser at det snart er over.
			const double Strength = Size * (0.45 + 0.55 * FMath::Min(1.f, On.Burn / 0.8f)) * (Flames == 1 ? 1.35 : 1.0);
			for (int32 Flame = 0; Flame < Flames; ++Flame)
			{
				const double Angle = Phase + UE_DOUBLE_TWO_PI * Flame / 3.0;
				const double Flicker = 1.0 + 0.28 * FMath::Sin(Clock * (17.0 + 3.0 * Flame) + Phase * 5.0 + Flame * 2.1);
				const double Tall = (Flame == 0 ? 66.0 : 48.0) * Strength * Flicker;
				const FVector Foot = Ground + Around(Angle, Flames == 1 ? 0.0 : 20.0 * Size, 52.0 * Size);
				const FQuat Lean = LeanOut(Clock * 3.0 + Phase + Flame, 0.16);
				Cones.Push(Foot + FVector(0.0, 0.0, Tall * 0.5), FVector(34.0 * Strength, 34.0 * Strength, Tall), Lean, FlameOuter, 1.4f);
				// Den gule kjernen er bredere nede og lavere, saa den synes foran den oransje.
				if (!bMany) { Balls.Push(Foot + FVector(-13.0, 0.0, Tall * 0.16), FVector(21.0, 21.0, 30.0) * Strength, Lean, FlameInner, 2.0f); }
			}
		}
		if (On.Charges > 0)
		{
			// En kule per ladning i ring over hodet, saa man kan telle dem.
			for (int32 Charge = 0; Charge < On.Charges; ++Charge)
			{
				const double Angle = Clock * 4.0 + UE_DOUBLE_TWO_PI * Charge / (ElementEffects::MaxCharges - 1);
				const double Beat = 1.0 + 0.2 * FMath::Sin(Clock * 14.0 + Charge);
				Balls.Push(Ground + Around(Angle, 34.0 * Size, 112.0 * Size), FVector(19.0 * Size * Beat), FQuat::Identity, Charge % 2 == 0 ? PinkColor : LemonColor, 2.0f);
			}
		}
		if (On.Root > 0.f)
		{
			// Skyter opp av bakken og griper innover. Synker igjen rett foer den slipper.
			const double Up = FMath::Min(1.0, On.RootAge / 0.12) * FMath::Min(1.0, On.Root / 0.2);
			for (int32 Vine = 0; Vine < Vines; ++Vine)
			{
				const double Angle = Phase + UE_DOUBLE_TWO_PI * Vine / Vines;
				const double Tall = (Vine % 2 == 0 ? 74.0 : 56.0) * Size * Up;
				Cones.Push(Ground + Around(Angle, 46.0 * Size, Tall * 0.45), FVector(20.0 * Size, 20.0 * Size, Tall), LeanOut(Angle, -0.38), Vine % 2 == 0 ? LeafColor : LeafLightColor, 0.8f);
				Balls.Push(Ground + Around(Angle, 30.0 * Size, Tall * 0.92), FVector(20.0 * Size * Up), FQuat::Identity, Vine % 2 == 0 ? BudColor : CreamColor, 0.9f);
			}
		}
	}
}

void AEffectManager::DrawWaves()
{
	using namespace EffectLook;
	using namespace ElementLook;
	const FLinearColor PinkColor(Pink);
	const FLinearColor LemonColor(Lemon);
	for (const FWaveLook& Look : Waves)
	{
		const double Time = Look.Age / WaveTime;
		const double Out = 1.0 - FMath::Square(1.0 - Time);
		const double Radius = Look.Wave.GetRadius() * (0.15 + 0.85 * Out);
		const double Thick = (14.0 + 26.0 * Look.Wave.Strength) * (1.0 - Time * Time);
		const double Length = UE_DOUBLE_TWO_PI * Radius / WaveParts * 1.5;
		const FVector Center(Look.Wave.Position.X, Look.Wave.Position.Y, 40.0);
		for (int32 Part = 0; Part < WaveParts; ++Part)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Part / WaveParts;
			const FQuat Turn(FVector::UpVector, Angle);
			Balls.Push(Center + Around(Angle, Radius, 0.0), FVector(Thick, Length, Thick), Turn, PinkColor, 1.8f);
			// Taggete krone, saa den skiller seg fra den jevne lydringen.
			if (Part % 3 == 0) { Cones.Push(Center + Around(Angle, Radius, Thick), FVector(Thick * 0.8, Thick * 0.8, Thick * 2.6), LeanOut(Angle, 0.5), LemonColor, 1.8f); }
		}
	}
}

void AEffectManager::DrawFlowers()
{
	using namespace EffectLook;
	using namespace ElementLook;
	const FLinearColor LeafColor(Leaf);
	const FLinearColor Center(Hordespill::Yellow);
	for (const FFlower& Flower : Flowers.GetFlowers())
	{
		const double Size = FFlowerSim::GetSize(Flower) * (1.1 + 0.35 * Flower.Variation);
		if (Size <= 0.01) { continue; }
		const FLinearColor Petal = Flower.Variation < 0.5f ? FLinearColor(Coral) : FLinearColor(Hordespill::Cream);
		const double Turn = Flower.Variation * UE_DOUBLE_TWO_PI + 0.12 * FMath::Sin(Clock * 1.6 + Flower.Variation * 9.0);
		const FVector Ground(Flower.Position.X, Flower.Position.Y, 0.0);
		const FVector Head = Ground + FVector(0.0, 0.0, 30.0 * Size);
		Cones.Push(Ground + FVector(0.0, 0.0, 15.0 * Size), FVector(11.0, 11.0, 32.0) * Size, FQuat::Identity, LeafColor, 0.1f);
		for (int32 Index = 0; Index < Petals; ++Index)
		{
			const double Angle = Turn + UE_DOUBLE_TWO_PI * Index / Petals;
			// Kronbladene er lange utover, flate, og loeftet litt i tuppen.
			const FQuat Rotation = FQuat(FVector::UpVector, Angle) * FQuat(FVector::RightVector, -0.3);
			Balls.Push(Head + Around(Angle, 17.0 * Size, 3.0 * Size), FVector(30.0, 20.0, 7.0) * Size, Rotation, Petal, 0.6f);
		}
		Balls.Push(Head + FVector(0.0, 0.0, 5.0 * Size), FVector(15.0, 15.0, 10.0) * Size, FQuat::Identity, Center, 0.8f);
	}
}
