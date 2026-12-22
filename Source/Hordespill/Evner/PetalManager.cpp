#include "PetalManager.h"

#include "../AbilityManager.h"
#include "../EffectManager.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../HordeRoster.h"
#include "../IldriPawn.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"

namespace PetalLook
{
	const FName Ability(TEXT("PetalRing"));
	/** Hun begynner naar en fiende er saa langt innenfor det ytterste. */
	constexpr float TriggerShare = 0.95f;
	/** Hvert kronblad har en hale av mindre blader etter seg. */
	constexpr int32 Tail = 4;
	constexpr int32 GardenPosts = 28;
	constexpr int32 StormPetals = 150;
	constexpr int32 MaxBalls = 1200;
	constexpr int32 MaxCones = 200;
	constexpr float HitKick = 0.05f;
	constexpr float StormKick = 0.35f;
	const FColor Golden(0xFF, 0xC8, 0x3D);
}

APetalManager::APetalManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	BallMesh = FInstancePool::Make(*this, TEXT("BladKuler"));
	ConeMesh = FInstancePool::Make(*this, TEXT("BladKjegler"));
}

void APetalManager::BeginPlay()
{
	Super::BeginPlay();
	Balls.SetUp(BallMesh, TEXT("/Engine/BasicShapes/Sphere.Sphere"), PetalLook::MaxBalls);
	Cones.SetUp(ConeMesh, TEXT("/Engine/BasicShapes/Cone.Cone"), PetalLook::MaxCones);
	Struck.Init(false, FHordeSim::MaxSlots);
}

void APetalManager::ResetForRun()
{
	Rings.Reset();
	Garden.Reset();
	Storm.Reset();
}

FFlowerSim* APetalManager::FindFlowers() const
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	AEffectManager* Effects = Horde ? Horde->GetEffects() : nullptr;
	return Effects ? &Effects->EditFlowers() : nullptr;
}

void APetalManager::GrowGarden(const FVector2f& Center, EHordeDamage Source)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	FFlowerSim* Flowers = FindFlowers();
	if (!GameMode || !Flowers) { return; }
	GardenSource = Source;
	Garden.Begin(Center, GameMode->GetFactors().Area, *Flowers);
}

bool APetalManager::RaiseStorm(const FVector2f& Player)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	FFlowerSim* Flowers = FindFlowers();
	if (!Flowers || !Storm.Begin(Player, *Flowers)) { return false; }
	if (AIldriPawn* Ildri = GameMode->GetIldri()) { Ildri->AddCameraKick(PetalLook::StormKick); }
	return true;
}

void APetalManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AHordeGameMode* GameMode = AHordeGameMode::Get(this);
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
	AreaScale = Factors.Area;
	const FVector Body = Ildri->GetActorLocation();
	const FVector2f Place = FVector2f(FVector2D(Body));
	FVector Target = FVector::ZeroVector;
	FVector TargetVelocity = FVector::ZeroVector;
	if (bFighting && UHordeSelection::HasAbility(this, PetalLook::Ability))
	{
		const float Range = Rings.GetSettings().EndRadius * Factors.Area * PetalLook::TriggerShare;
		if (Rings.TickTrigger(DeltaSeconds, Horde->FindNearest(Body, Range, Target, TargetVelocity), Factors.AttackSpeed))
		{
			Rings.Launch(Factors.Area * GameMode->GetUpgrades()->GetWeapon().NextAttack().Area, GameMode->RollCrit());
			Ildri->NotifyCast((Target - Body).GetSafeNormal2D());
		}
	}
	bool bHit = false;
	Rings.Step(DeltaSeconds, [&](FPetalRingSim::FWave& Wave, float Reach)
	{
		const FPetalRingSettings& Settings = Rings.GetSettings();
		Horde->HitInCircle(Body, Reach, Settings.Damage * Factors.Damage * Wave.Power, Settings.Knockback * GameMode->GetUpgrades()->GetWeapon().GetKnockback(), EHordeEffect::Rooted, Wave.Struck,
			[&](const FVector2f& Offset, float EnemyRadius) { return Rings.Hits(Wave, Offset, EnemyRadius); }, [&bHit](const FHordeHit&) { bHit = true; }, EHordeDamage::Basic);
	});
	if (bHit) { Ildri->AddCameraKick(PetalLook::HitKick); }

	const float Healed = Garden.Step(DeltaSeconds, Place, [&]()
	{
		Struck.Init(false, FHordeSim::MaxSlots);
		const FSafeGardenSettings& Settings = Garden.GetSettings();
		const FVector2f& Center = Garden.GetCenter();
		Horde->HitInCircle(FVector(Center.X, Center.Y, 0.0), Garden.GetRadius() + Settings.Edge * 0.5f, Settings.Damage * Factors.Damage, 0.f, EHordeEffect::Rooted, Struck,
			[this](const FVector2f& Offset, float EnemyRadius) { return Garden.IsAtEdge(Offset, EnemyRadius); }, [](const FHordeHit&) {}, GardenSource);
	});
	if (Healed > 0.f)
	{
		const float Before = Ildri->GetHealth();
		Ildri->Heal(Healed);
		GameMode->GetCounter().AddHealing(GardenSource == EHordeDamage::AssistOne ? 1 : GardenSource == EHordeDamage::AssistTwo ? 2 : 0, Ildri->GetHealth() - Before);
	}

	if (Storm.IsActive())
	{
		const FVector2f& Eye = Storm.GetCenter();
		const bool bTarget = Horde->FindNearest(FVector(Eye.X, Eye.Y, 0.0), 2500.f, Target, TargetVelocity);
		const FVector2f Goal = FVector2f(FVector2D(Target));
		Storm.Step(DeltaSeconds, bTarget ? &Goal : nullptr, [&]()
		{
			Struck.Init(false, FHordeSim::MaxSlots);
			const FVector2f& Center = Storm.GetCenter();
			// Uten Bloom, ellers ville den plantet hagen paa nytt mens den tar den.
			Horde->HitInCircle(FVector(Center.X, Center.Y, 0.0), Storm.GetRadius() * Factors.Area, Storm.GetDamage() * Factors.Damage, 0.f, EHordeEffect::None, Struck, [](const FHordeHit&) {}, EHordeDamage::Burst);
		});
	}

	Balls.Begin();
	Cones.Begin();
	DrawRings(Place);
	DrawGarden();
	DrawStorm();
	Balls.Flush();
	Cones.Flush();
}

void APetalManager::DrawRings(const FVector2f& Player)
{
	using namespace ElementLook;
	const FPetalRingSettings& Settings = Rings.GetSettings();
	const FLinearColor Colors[] = { FLinearColor(Coral), FLinearColor(Hordespill::Cream) };
	for (const FPetalRingSim::FWave& Wave : Rings.GetWaves())
	{
		const double Fade = FMath::Clamp((Settings.Time - Wave.Age) / 0.15f, 0.f, 1.f);
		const double Size = Settings.PetalRadius * Wave.Area * 2.0 * Fade;
		for (int32 Petal = 0; Petal < Settings.Petals; ++Petal)
		{
			for (int32 Part = 0; Part <= PetalLook::Tail; ++Part)
			{
				FPetalRingSim::FWave Earlier;
				Earlier.Area = Wave.Area;
				Earlier.Angle = Wave.Angle;
				Earlier.Age = Wave.Age - 0.035f * Part;
				if (Earlier.Age < 0.f) { break; }
				const FVector2f Spot = Player + Rings.GetPetal(Earlier, Petal);
				const double Share = 1.0 - 0.18 * Part;
				const double Angle = Earlier.Age * 9.0 + Petal;
				Balls.Push(FVector(Spot.X, Spot.Y, 60.0 + 14.0 * FMath::Sin(Angle)), FVector(Size, Size * 0.55, 12.0) * Share, FQuat(FVector::UpVector, Angle) * FQuat(FVector::ForwardVector, 0.35), Colors[(Petal + Part) % 2], Part == 0 ? 1.5f : 1.f);
			}
		}
	}
}

void APetalManager::DrawGarden()
{
	using namespace ElementLook;
	const double Size = Garden.GetSize();
	if (Size <= 0.01) { return; }
	const FVector Center(Garden.GetCenter().X, Garden.GetCenter().Y, 0.0);
	const double Radius = Garden.GetRadius();
	const FLinearColor Carpet = FMath::Lerp(FLinearColor(LeafLight), FLinearColor(Hordespill::Cream), 0.4f);
	// Lys flate der hun leges, og en hekk langs kanten.
	Balls.Push(Center + FVector(0.0, 0.0, 1.0), FVector(Radius * 2.0 * Size, Radius * 2.0 * Size, 6.0), FQuat::Identity, Carpet, 0.35f);
	for (int32 Post = 0; Post < PetalLook::GardenPosts; ++Post)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Post / PetalLook::GardenPosts;
		const double Tall = (Post % 2 == 0 ? 70.0 : 50.0) * Size * (1.0 + 0.08 * FMath::Sin(Clock * 3.0 + Post));
		const FVector Foot = Center + Around(Angle, Radius, 0.0);
		Cones.Push(Foot + FVector(0.0, 0.0, Tall * 0.5), FVector(30.0, 30.0, Tall), LeanOut(Angle, 0.25), FLinearColor(Leaf), 0.7f);
		Balls.Push(Foot + Around(Angle, Tall * 0.2, Tall), FVector(28.0 * Size), FQuat::Identity, Post % 2 == 0 ? FLinearColor(Coral) : FLinearColor(Hordespill::Cream), 1.1f);
	}
	// Gnister som stiger, saa det synes at den leger.
	for (int32 Index = 0; Index < 18; ++Index)
	{
		const double Rise = FMath::Frac(Clock * 0.6 + Index * 0.37);
		const FVector Spot = Center + Around(Index * 2.4, Radius * 0.85 * FMath::Sqrt((Index + 0.5) / 18.0), 20.0 + 130.0 * Rise);
		Balls.Push(Spot, FVector(13.0 * Size * (1.0 - Rise)), FQuat::Identity, FLinearColor(LeafLight), 2.f);
	}
}

void APetalManager::DrawStorm()
{
	using namespace ElementLook;
	const double Size = Storm.GetSize();
	if (Size <= 0.01) { return; }
	const TArray<FVector2f>& Joined = Storm.GetJoined();
	const FVector Center(Storm.GetCenter().X, Storm.GetCenter().Y, 0.0);
	const double Radius = Storm.GetRadius() * AreaScale;
	const FLinearColor Gold(PetalLook::Golden);
	const FLinearColor Colors[] = { Gold, FLinearColor(Hordespill::Cream), FLinearColor(Hordespill::Yellow) };
	Balls.Push(Center + FVector(0.0, 0.0, 2.0), FVector(Radius * 2.0 * Size, Radius * 2.0 * Size, 8.0), FQuat::Identity, Gold, 0.5f);
	// Hvert blad kommer fra blomsten sin og inn i virvelen.
	const double Gather = FMath::SmoothStep(0.0, 1.0, FMath::Clamp(Storm.GetAge() / 0.55, 0.0, 1.0));
	for (int32 Index = 0; Index < PetalLook::StormPetals; ++Index)
	{
		const double Share = FMath::Frac(Index * 0.618034);
		const double Height = 20.0 + 250.0 * Share;
		// Traktform: smal nederst og bred oeverst.
		const double Out = Radius * (0.45 + 0.55 * Share) * (0.85 + 0.15 * FMath::Sin(Index * 1.7));
		const double Angle = Index * 2.4 + Clock * (7.0 - 3.0 * Share);
		const FVector Swirl = Center + Around(Angle, Out, Height);
		const FVector2f& From = Joined[Index % Joined.Num()];
		const FVector Place = FMath::Lerp(FVector(From.X, From.Y, 40.0), Swirl, Gather);
		Balls.Push(Place, FVector(46.0, 24.0, 8.0) * FMath::Clamp((Storm.GetSettings().Time - Storm.GetAge()) / 0.4, 0.0, 1.0), FQuat(FVector::UpVector, Angle + UE_DOUBLE_HALF_PI) * FQuat(FVector::ForwardVector, 0.6), Colors[Index % 3], 1.8f);
	}
}
