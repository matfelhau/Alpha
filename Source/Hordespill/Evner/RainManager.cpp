#include "RainManager.h"

#include "../AbilityManager.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../HordeRoster.h"
#include "../IldriPawn.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"

namespace RainLook
{
	const FName Ability(TEXT("Drizzle"));
	constexpr float SplashTime = 0.25f;
	constexpr int32 MaxShowers = 8;
	constexpr int32 Drops = 36;
	/** Dammene slaar i fast takt, ikke i hvert bilde. */
	constexpr float PuddleTick = 0.25f;
	constexpr int32 MaxTiles = 320;
	constexpr float ShardTime = 0.4f;
	constexpr int32 MaxShards = 160;
	constexpr int32 ShardParts = 5;
	constexpr int32 MaxIce = 300;
	constexpr int32 MaxBalls = MaxShowers * (Drops + 1) + FPuddleSim::MaxPuddles * 2 + MaxTiles + 1 + MaxShards;
	constexpr int32 MaxCones = MaxIce * 2 + MaxShards * ShardParts;
	constexpr float FreezeKick = 0.25f;
	constexpr float ShatterKick = 0.02f;
}

ARainManager::ARainManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	BallMesh = FInstancePool::Make(*this, TEXT("RegnKuler"));
	ConeMesh = FInstancePool::Make(*this, TEXT("RegnKjegler"));
}

void ARainManager::BeginPlay()
{
	Super::BeginPlay();
	Balls.SetUp(BallMesh, TEXT("/Engine/BasicShapes/Sphere.Sphere"), RainLook::MaxBalls);
	Cones.SetUp(ConeMesh, TEXT("/Engine/BasicShapes/Cone.Cone"), RainLook::MaxCones);
	Struck.Init(false, FHordeSim::MaxSlots);
}

void ARainManager::ResetForRun()
{
	Puddles.Reset();
	Frost.Reset();
	Showers.Reset();
	Shards.Reset();
	Cooldown = 0.f;
	bRing = false;
}

bool ARainManager::CloseRing()
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	if (!Ildri || !Puddles.Close(FVector2f(FVector2D(Ildri->GetActorLocation())))) { return false; }
	bRing = false;
	// Et rutenett av flate kuler, tett nok til at de flyter sammen.
	const FVector2f& Center = Puddles.GetLakeCenter();
	const float Radius = Puddles.GetLakeRadius();
	TileSize = FMath::Max(80.f, Radius * FMath::Sqrt(UE_PI / RainLook::MaxTiles));
	Tiles.Reset();
	const int32 Side = FMath::CeilToInt32(Radius / TileSize);
	for (int32 X = -Side; X <= Side; ++X)
	{
		for (int32 Y = -Side; Y <= Side && Tiles.Num() < RainLook::MaxTiles; ++Y)
		{
			const FVector2f Place = Center + FVector2f(static_cast<float>(X), static_cast<float>(Y)) * TileSize;
			if (Puddles.IsInLake(Place, TileSize * 0.3f)) { Tiles.Add(Place); }
		}
	}
	return true;
}

bool ARainManager::HasSoaked(int32 Count) const
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Horde) { return false; }
	const FHordeSim& Sim = Horde->GetSim();
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		if (Sim.HasEffect(Index, EHordeEffect::Soaked) && Sim.IsAlive(Index) && --Count <= 0) { return true; }
	}
	return false;
}

bool ARainManager::Freeze(const FVector2f& Center)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Horde) { return false; }
	const FHordeSim& Sim = Horde->GetSim();
	TArray<FFrostSim::FFrozen> Wet;
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		if (Sim.HasEffect(Index, EHordeEffect::Soaked) && Sim.IsAlive(Index)) { Wet.Add({ Sim.GetState(Index).Slot, Sim.GetPosition(Index), 0.f }); }
	}
	if (Wet.Num() == 0) { return false; }
	Frost.Begin(Center, MoveTemp(Wet));
	if (AIldriPawn* Ildri = GameMode->GetIldri()) { Ildri->AddCameraKick(RainLook::FreezeKick); }
	return true;
}

void ARainManager::PourHelper(const FVector2f& Center, EHordeDamage Source)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (!GameMode) { return; }
	const FUpgradeFactors& Factors = GameMode->GetFactors();
	if (Showers.Num() < RainLook::MaxShowers) { Showers.Add({ Center, Drizzle.HelperRadius * Factors.Area, Drizzle.HelperDamage * Factors.Damage, 0.f, Source, false }); }
}

void ARainManager::HoldFrozen(FHordeSim& Sim) const
{
	TBitArray<> Held;
	Held.Init(false, FHordeSim::MaxSlots);
	for (const FFrostSim::FFrozen& One : Frost.GetFrozen()) { Held[One.Slot] = true; }
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		FHordeEnemyState& State = Sim.EditState(Index);
		// Bosser og andre store gaar videre, som ved vanlige treff.
		if (Held[State.Slot] && Sim.IsAlive(Index) && !EnemyKinds::IsLarge(State.Kind)) { State.Stun = FMath::Max(State.Stun, 0.1f); }
	}
}

void ARainManager::Tick(float DeltaSeconds)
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
	const bool bFighting = Ildri->IsAlive() && !GameMode->IsRunOver();
	if (!bFighting) { ResetForRun(); }

	const FUpgradeFactors& Factors = GameMode->GetFactors();
	const FVector Body = Ildri->GetActorLocation();
	const FVector2f Place = FVector2f(FVector2D(Body));
	const bool bRain = bFighting && UHordeSelection::HasAbility(this, RainLook::Ability);
	if (bRain)
	{
		Cooldown = FMath::Max(0.f, Cooldown - DeltaSeconds * Factors.AttackSpeed);
		FVector Target = FVector::ZeroVector;
		FVector TargetVelocity = FVector::ZeroVector;
		if (Cooldown <= 0.f && Horde->FindNearest(Body, Drizzle.Range * Factors.Area, Target, TargetVelocity))
		{
			Cooldown = Drizzle.Interval;
			const float Area = Factors.Area * GameMode->GetUpgrades()->GetWeapon().NextAttack().Area;
			// Litt foran fienden, dit den er naar regnet treffer.
			const FVector Ahead = Target + TargetVelocity * Drizzle.FallTime;
			if (Showers.Num() < RainLook::MaxShowers) { Showers.Add({ FVector2f(FVector2D(Ahead)), Drizzle.Radius * Area, Drizzle.Damage * Factors.Damage, 0.f, EHordeDamage::Basic, false }); }
			Ildri->NotifyCast((Target - Body).GetSafeNormal2D());
		}
	}
	for (int32 Index = Showers.Num() - 1; Index >= 0; --Index)
	{
		FShower& Shower = Showers[Index];
		Shower.Age += DeltaSeconds;
		if (!Shower.bFallen && Shower.Age >= Drizzle.FallTime)
		{
			Shower.bFallen = true;
			Struck.Init(false, FHordeSim::MaxSlots);
			Horde->HitInCircle(FVector(Shower.Center.X, Shower.Center.Y, 0.0), Shower.Radius, Shower.Damage, 0.f, EHordeEffect::Soaked, Struck, [](const FHordeHit&) {}, Shower.Source);
		}
		if (Shower.Age >= Drizzle.FallTime + RainLook::SplashTime) { Showers.RemoveAtSwap(Index, EAllowShrinking::No); }
	}

	Puddles.Step(DeltaSeconds, Place, bRain);
	bRing = bRain && Puddles.FindRing(Place) != INDEX_NONE;
	SincePuddles += DeltaSeconds;
	if (SincePuddles >= RainLook::PuddleTick)
	{
		SincePuddles = 0.f;
		for (const FPuddle& Puddle : Puddles.GetPuddles())
		{
			Horde->HitTrail(Puddle.Position, Puddle.Position, Drizzle.PuddleRadius * Factors.Area, Drizzle.PuddleDamage * Factors.Damage, Drizzle.PuddleInterval, EHordeEffect::Soaked, EHordeDamage::Basic);
		}
	}
	Puddles.StepLake(DeltaSeconds, [&]()
	{
		Struck.Init(false, FHordeSim::MaxSlots);
		const FVector2f Center = Puddles.GetLakeCenter();
		Horde->HitInCircle(FVector(Center.X, Center.Y, 0.0), Puddles.GetLakeRadius(), Puddles.GetStillwater().Damage * Factors.Damage, 0.f, EHordeEffect::Soaked, Struck,
			[&](const FVector2f& Offset, float EnemyRadius) { return Puddles.IsInLake(Center + Offset, EnemyRadius); }, [](const FHordeHit&) {}, EHordeDamage::Trail);
	});

	if (Frost.IsRunning())
	{
		FHordeSim& Sim = Horde->GetSim();
		HoldFrozen(Sim);
		TBitArray<> Due;
		Due.Init(false, FHordeSim::MaxSlots);
		bool bAny = false;
		Frost.Step(DeltaSeconds, [&](const FFrostSim::FFrozen& One) { Due[One.Slot] = true; bAny = true; });
		for (int32 Index = 0; bAny && Index < Sim.Num(); ++Index)
		{
			// En ny fiende kan ha faatt samme plass. Den er ikke vaat.
			if (!Due[Sim.GetState(Index).Slot] || !Sim.IsAlive(Index) || !Sim.HasEffect(Index, EHordeEffect::Soaked)) { continue; }
			const FHordeEnemyState& State = Sim.GetState(Index);
			const float Damage = Frost.GetSettings().GetDamage(State.MaxHealth, Factors.Damage, EnemyKinds::IsBoss(State.Kind));
			if (Shards.Num() < RainLook::MaxShards) { Shards.Add({ Sim.GetPosition(Index), 0.f }); }
			// Horden gir EXP for drapene i neste bilde.
			Sim.HitOne(Index, FVector2f(0.f, 0.f), Damage, 0.f, EHordeEffect::None, EHordeDamage::Burst);
		}
		if (bAny) { Ildri->AddCameraKick(RainLook::ShatterKick); }
	}

	Balls.Begin();
	Cones.Begin();
	DrawShowers();
	DrawPuddles();
	DrawLake();
	DrawIce();
	Balls.Flush();
	Cones.Flush();
	for (int32 Index = Shards.Num() - 1; Index >= 0; --Index)
	{
		Shards[Index].Age += DeltaSeconds;
		if (Shards[Index].Age >= RainLook::ShardTime) { Shards.RemoveAtSwap(Index, EAllowShrinking::No); }
	}
}

void ARainManager::DrawShowers()
{
	const FLinearColor Colors[] = { FLinearColor(ElementLook::Water), FLinearColor(ElementLook::Foam) };
	for (const FShower& Shower : Showers)
	{
		const FVector Ground(Shower.Center.X, Shower.Center.Y, 0.0);
		const double Splash = FMath::Clamp((Shower.Age - Drizzle.FallTime) / RainLook::SplashTime, 0.f, 1.f);
		for (int32 Drop = 0; Drop < RainLook::Drops; ++Drop)
		{
			const double Out = Shower.Radius * FMath::Sqrt((Drop + 0.5) / RainLook::Drops);
			const double Angle = Drop * 2.4;
			if (Splash <= 0.0)
			{
				// Draapene faller litt ulikt, og lander samtidig med treffet.
				const double Left = 1.0 - Shower.Age / Drizzle.FallTime;
				const double Height = (320.0 + 90.0 * (Drop % 4)) * Left;
				Balls.Push(Ground + ElementLook::Around(Angle, Out, Height + 20.0), FVector(9.0, 9.0, 62.0), FQuat::Identity, Colors[Drop % 2], 1.6f);
			}
			else
			{
				const double Height = 70.0 * FMath::Sin(Splash * UE_DOUBLE_PI);
				Balls.Push(Ground + ElementLook::Around(Angle, Out + 26.0 * Splash, Height), FVector(15.0 * (1.0 - Splash)), FQuat::Identity, Colors[Drop % 2], 1.6f);
			}
		}
		if (Splash > 0.0) { Balls.Push(Ground + FVector(0.0, 0.0, 3.0), FVector(Shower.Radius * 2.0, Shower.Radius * 2.0, 7.0 * (1.0 - Splash)), FQuat::Identity, Colors[0], 0.5f); }
	}
}

void ARainManager::DrawPuddles()
{
	const FLinearColor Deep(ElementLook::Water);
	const FLinearColor Foam(ElementLook::Foam);
	const float AreaScale = AHordeGameMode::Get(this)->GetFactors().Area;
	for (const FPuddle& Puddle : Puddles.GetPuddles())
	{
		const double Size = FMath::Min(1.f, Puddle.Age / 0.2f) * FMath::Clamp((Drizzle.PuddleTime - Puddle.Age) / 0.8f, 0.f, 1.f);
		if (Size <= 0.01) { continue; }
		const double Wide = Drizzle.PuddleRadius * AreaScale * 2.0 * Size;
		const FVector Ground(Puddle.Position.X, Puddle.Position.Y, 0.0);
		// Hele sporet lyser naar ringen kan sluttes.
		const double Beat = bRing ? 0.5 + 0.5 * FMath::Sin(Clock * 9.0) : 0.0;
		Balls.Push(Ground + FVector(0.0, 0.0, 1.0), FVector(Wide, Wide, 5.0), FQuat::Identity, FMath::Lerp(Deep, Foam, static_cast<float>(0.15 + 0.5 * Beat)), static_cast<float>(0.5 + 1.2 * Beat));
		const double Ripple = FMath::Frac(Clock * 0.8 + Puddle.Position.X * 0.01);
		Balls.Push(Ground + FVector(0.0, 0.0, 3.0), FVector(Wide * 0.5 * Ripple, Wide * 0.5 * Ripple, 4.0), FQuat::Identity, Foam, static_cast<float>(0.8 * (1.0 - Ripple)));
	}
}

void ARainManager::DrawLake()
{
	const double Size = Puddles.GetLakeSize();
	if (Size <= 0.01) { return; }
	const FLinearColor Deep(ElementLook::Water);
	const FLinearColor Foam(ElementLook::Foam);
	const FVector2f& Center = Puddles.GetLakeCenter();
	for (const FVector2f& Tile : Tiles)
	{
		// Fylles fra kanten og innover.
		const double Share = FMath::Sqrt(FVector2f::DistSquared(Tile, Center)) / FMath::Max(1.f, Puddles.GetLakeRadius());
		const double Filled = FMath::Clamp(Size * 2.0 - (1.0 - Share), 0.0, 1.0);
		const double Wave = FMath::Sin(Clock * 2.4 + Tile.X * 0.011 + Tile.Y * 0.017);
		Balls.Push(FVector(Tile.X, Tile.Y, 1.0 + Wave), FVector(TileSize * 1.9 * Filled, TileSize * 1.9 * Filled, 7.0), FQuat::Identity, FMath::Lerp(Deep, Foam, static_cast<float>(0.18 + 0.12 * Wave)), 0.6f);
	}
}

void ARainManager::DrawIce()
{
	const FLinearColor Ice = FMath::Lerp(FLinearColor(ElementLook::Foam), FLinearColor(ElementLook::Water), 0.25f);
	const FLinearColor Bright(ElementLook::Foam);
	const double Grown = FMath::Min(1.f, Frost.GetAge() / 0.15f);
	const TConstArrayView<FFrostSim::FFrozen> Frozen = Frost.GetFrozen();
	for (int32 Index = 0; Index < FMath::Min(Frozen.Num(), RainLook::MaxIce); ++Index)
	{
		const FVector Ground(Frozen[Index].Position.X, Frozen[Index].Position.Y, 0.0);
		const double Turn = Index * 2.4;
		Cones.Push(Ground + FVector(0.0, 0.0, 70.0 * Grown), FVector(74.0, 74.0, 150.0 * Grown), ElementLook::LeanOut(Turn, 0.12), Ice, 1.1f);
		Cones.Push(Ground + ElementLook::Around(Turn, 34.0, 38.0 * Grown), FVector(40.0, 40.0, 84.0 * Grown), ElementLook::LeanOut(Turn, 0.5), Bright, 1.3f);
	}
	for (const FShard& Shard : Shards)
	{
		const double Time = Shard.Age / RainLook::ShardTime;
		const double Fade = 1.0 - Time;
		const FVector Ground(Shard.Position.X, Shard.Position.Y, 0.0);
		Balls.Push(Ground + FVector(0.0, 0.0, 60.0), FVector(110.0 * FMath::Max(0.0, 1.0 - Time * 2.5)), FQuat::Identity, Bright, 2.4f);
		for (int32 Part = 0; Part < RainLook::ShardParts; ++Part)
		{
			const double Angle = Shard.Position.X * 0.02 + UE_DOUBLE_TWO_PI * Part / RainLook::ShardParts;
			const double Height = 60.0 + 130.0 * Time - 190.0 * Time * Time;
			Cones.Push(Ground + ElementLook::Around(Angle, 20.0 + 130.0 * Time, Height), FVector(20.0, 20.0, 58.0) * Fade, ElementLook::LeanOut(Angle, 1.1 + 4.0 * Time), Part % 2 == 0 ? Bright : Ice, 1.7f);
		}
	}
}
