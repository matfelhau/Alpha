#include "EffectManager.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "EchoRules.h"
#include "Engine/StaticMesh.h"
#include "HordespillTypes.h"
#include "InkedRules.h"
#include "Materials/MaterialInterface.h"

namespace EffectLook
{
	/** Samme rosa og gult som lydringene til Lyric. */
	const FColor Pink(0xFF, 0x2E, 0x9A);
	const FColor Lemon(0xFF, 0xE8, 0x3C);
	/** Lyst og gult, saa det skiller seg fra gresset. Knoppene i korall og krem er det som synes best. */
	const FColor Leaf(0xA8, 0xE0, 0x3C);
	const FColor LeafLight(0xE2, 0xF5, 0x7A);
	const FColor Coral(0xFF, 0x6F, 0x7D);
	const FColor Water(0x1E, 0x8C, 0xFF);
	const FColor Foam(0xD2, 0xF6, 0xFF);
	const FColor Violet(0x8A, 0x4D, 0xFF);
	const FColor PaleGold(0xFF, 0xEE, 0xA8);
	const FColor Void(0x12, 0x0A, 0x2E);
	const FColor Rim(0xE6, 0xD8, 0xFF);
	const FColor Steel(0xB9, 0xC6, 0xD2);
	const FColor Spark(0x1F, 0xE0, 0xC4);
	const FColor Ink(0x1C, 0x1A, 0x20);
	const FColor Crimson(0xD0, 0x1A, 0x2A);

	constexpr int32 MaxWaves = 16;
	constexpr int32 WaveParts = 36;
	constexpr float WaveTime = 0.38f;
	constexpr int32 MaxEchoes = 96;
	constexpr int32 EchoParts = 12;
	constexpr float EchoTime = 0.3f;
	constexpr int32 MaxLeaps = 64;
	constexpr int32 LeapParts = 5;
	constexpr float LeapTime = 0.28f;
	constexpr int32 MaxBursts = 48;
	constexpr int32 BurstParts = 14;
	constexpr float BurstTime = 0.42f;
	constexpr int32 Petals = 5;

	// Med full horde faar hver fiende faerre deler. Fargen paa kroppen viser fortsatt effekten.
	constexpr int32 ManyEnemies = 500;
	constexpr int32 MaxBalls = 9000;
	constexpr int32 MaxCones = 8000;

	/** Hvor hoeyt kroppen er mot en vanlig fiende med samme radius, saa flammene sitter paa ryggen. Lampwisp svever. */
	constexpr double BodyHeight[EnemyKinds::Num] = { 1.0, 0.95, 0.85, 0.75, 1.55, 1.0, 1.0 };
	/** Delene slutter aa vokse her. Paa stoerre fiender blir det flere av dem i stedet. */
	constexpr double MaxPartSize = 1.5;

	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);

	FVector Around(double Angle, double Radius, double Z) { return FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Z); }
	/** Kjeglen peker oppover, og toppen heller Lean radianer bort fra midten i retningen Angle. */
	FQuat LeanOut(double Angle, double Lean) { return FQuat(FVector(-FMath::Sin(Angle), FMath::Cos(Angle), 0.0), Lean); }
}

AEffectManager::AEffectManager()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	BallMesh = MakeMesh(TEXT("EffektKuler"));
	ConeMesh = MakeMesh(TEXT("EffektKjegler"));
}

UInstancedStaticMeshComponent* AEffectManager::MakeMesh(const TCHAR* Name)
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
	Mesh->bAffectDistanceFieldLighting = false;
	Mesh->bAffectDynamicIndirectLighting = false;
	Mesh->bVisibleInRayTracing = false;
	return Mesh;
}

void AEffectManager::BeginPlay()
{
	Super::BeginPlay();
	SetUp(Balls, BallMesh, TEXT("/Engine/BasicShapes/Sphere.Sphere"), EffectLook::MaxBalls);
	SetUp(Cones, ConeMesh, TEXT("/Engine/BasicShapes/Cone.Cone"), EffectLook::MaxCones);
	Waves.Reserve(EffectLook::MaxWaves);
	Echoes.Reserve(EffectLook::MaxEchoes);
}

void AEffectManager::SetUp(FPool& Pool, UInstancedStaticMeshComponent* Mesh, const TCHAR* MeshPath, int32 Count)
{
	if (UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, MeshPath)) { Mesh->SetStaticMesh(Shape); }
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath)) { Mesh->SetMaterial(0, Material); }
	Pool.Mesh = Mesh;
	Pool.Transforms.Init(EffectLook::Hidden, Count);
	Pool.Data.Init(0.f, Count * Hordespill::ToonCustomDataFloats);
	Mesh->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Mesh->AddInstances(Pool.Transforms, false, false, false);
}

void AEffectManager::ResetForRun()
{
	Flowers.Reset();
	Waves.Reset();
	Echoes.Reset();
	Leaps.Reset();
	Bursts.Reset();
}

void AEffectManager::AddWave(const FHordeWave& Wave)
{
	// Fullt: den eldste er nesten borte uansett.
	if (Waves.Num() >= EffectLook::MaxWaves) { Waves.RemoveAt(0, EAllowShrinking::No); }
	Waves.Add({ Wave, 0.f });
}

void AEffectManager::AddEcho(const FHordeEcho& Echo)
{
	// Fullt: resten synes paa blinket i kroppen.
	if (Echoes.Num() < EffectLook::MaxEchoes) { Echoes.Add({ Echo, 0.f }); }
}

void AEffectManager::AddLeap(const FHordeLeap& Leap)
{
	if (Leaps.Num() < EffectLook::MaxLeaps) { Leaps.Add({ Leap, 0.f }); }
}

void AEffectManager::AddBurst(const FVector2f& Center)
{
	if (Bursts.Num() < EffectLook::MaxBursts) { Bursts.Add({ Center, 0.f }); }
}

void AEffectManager::Update(float DeltaSeconds, const FHordeSim& Horde, const FScrapSim& Scrap, const FWildfireSim& Wildfire, const FSteamSim& Steam)
{
	if (!Balls.Mesh) { return; }
	Clock = FMath::Fmod(Clock + DeltaSeconds, 1000.f);
	Flowers.Step(DeltaSeconds);

	Balls.Used = 0;
	Cones.Used = 0;
	DrawWaves();
	DrawEchoes();
	DrawLeaps();
	DrawBursts();
	DrawScrap(Scrap);
	DrawFlowers();
	DrawWildfire(Wildfire);
	DrawSteam(Steam);
	DrawEnemies(Horde);
	Flush(Balls);
	Flush(Cones);

	// Eldes etter tegningen, saa en ny boelge vises fra starten.
	for (int32 Index = Waves.Num() - 1; Index >= 0; --Index)
	{
		Waves[Index].Age += DeltaSeconds;
		if (Waves[Index].Age >= EffectLook::WaveTime) { Waves.RemoveAt(Index, EAllowShrinking::No); }
	}
	for (int32 Index = Leaps.Num() - 1; Index >= 0; --Index)
	{
		Leaps[Index].Age += DeltaSeconds;
		if (Leaps[Index].Age >= EffectLook::LeapTime) { Leaps.RemoveAtSwap(Index, EAllowShrinking::No); }
	}
	for (int32 Index = Bursts.Num() - 1; Index >= 0; --Index)
	{
		Bursts[Index].Age += DeltaSeconds;
		if (Bursts[Index].Age >= EffectLook::BurstTime) { Bursts.RemoveAtSwap(Index, EAllowShrinking::No); }
	}
	for (int32 Index = Echoes.Num() - 1; Index >= 0; --Index)
	{
		Echoes[Index].Age += DeltaSeconds;
		if (Echoes[Index].Age >= EffectLook::EchoTime) { Echoes.RemoveAtSwap(Index, EAllowShrinking::No); }
	}
}

FLinearColor AEffectManager::TintBody(const FLinearColor& Base, const FShownEffects& On, float& OutGlow)
{
	FLinearColor Color = Base;
	OutGlow = 0.f;
	// Nederst, saa fargen fra et annet element fortsatt synes.
	if (On.bInked) { Color = FMath::Lerp(Color, FLinearColor(EffectLook::Ink), 0.7f); }
	if (On.bMagnetized)
	{
		Color = FMath::Lerp(Color, FMath::Lerp(FLinearColor(EffectLook::Steel), FLinearColor(EffectLook::Spark), 0.35f), 0.6f);
		OutGlow = 0.2f;
	}
	if (On.bCrushed) { Color = FMath::Lerp(Color, FLinearColor(EffectLook::Void), 0.6f); }
	if (On.bEcho)
	{
		Color = FMath::Lerp(Color, FLinearColor(EffectLook::Violet), 0.45f);
		OutGlow = 0.25f;
	}
	if (On.bSoaked)
	{
		// Vaat glans, ikke heldekkende, saa man fortsatt ser hvilken fiende det er.
		Color = FMath::Lerp(Color, FLinearColor(EffectLook::Water), 0.55f);
		OutGlow = 0.3f;
	}
	if (On.bRooted)
	{
		// Lys og gulhvit, for groent forsvinner mot gresset.
		Color = FMath::Lerp(Color, FMath::Lerp(FLinearColor(EffectLook::LeafLight), FLinearColor(Hordespill::Cream), 0.5f), 0.7f);
		OutGlow = 0.3f;
	}
	if (On.Charges > 0)
	{
		const float Loaded = static_cast<float>(On.Charges) / ElementEffects::MaxCharges;
		Color = FMath::Lerp(Color, FLinearColor(EffectLook::Pink), 0.45f + 0.45f * Loaded);
		OutGlow = FMath::Max(OutGlow, 0.25f + 0.75f * Loaded);
	}
	if (On.bBurning)
	{
		Color = FMath::Lerp(Color, FLinearColor(Hordespill::Red), 0.7f);
		OutGlow = FMath::Max(OutGlow, 0.5f);
	}
	return Color;
}

void AEffectManager::DrawEnemies(const FHordeSim& Horde)
{
	using namespace EffectLook;
	const FLinearColor FlameOuter = FMath::Lerp(FLinearColor(Hordespill::Red), FLinearColor(Hordespill::Orange), 0.6f);
	const FLinearColor FlameInner(Hordespill::Yellow);
	const FLinearColor LeafColor(Leaf);
	const FLinearColor LeafLightColor(LeafLight);
	const FLinearColor BudColor(Coral);
	const FLinearColor CreamColor(Hordespill::Cream);
	const FLinearColor PinkColor(Pink);
	const FLinearColor LemonColor(Lemon);
	const FLinearColor WaterColor(Water);
	const FLinearColor FoamColor(Foam);
	const FLinearColor VioletColor(Violet);
	const FLinearColor GoldColor(PaleGold);
	const FLinearColor VoidColor(Void);
	const FLinearColor RimColor(Rim);
	const FLinearColor SteelColor(Steel);
	const FLinearColor SparkColor(Spark);
	const FLinearColor InkColor(Ink);
	const FLinearColor CrimsonColor(Crimson);
	const bool bMany = Horde.GetAliveCount() > ManyEnemies;
	const int32 Flames = bMany ? 1 : 3;
	const int32 Vines = bMany ? 3 : 6;
	const int32 Drops = bMany ? 2 : 5;
	const int32 Hours = bMany ? 4 : 8;
	const int32 Shards = bMany ? 2 : 4;
	const int32 Blots = bMany ? 1 : 3;

	for (int32 Index = 0; Index < Horde.Num(); ++Index)
	{
		if (!Horde.IsAlive(Index)) { continue; }
		const FHordeEffects& On = Horde.GetEffects(Index);
		if (!FShownEffects(On).IsAny()) { continue; }

		const FHordeEnemyState& State = Horde.GetState(Index);
		const FVector2f& Flat = Horde.GetPosition(Index);
		const FVector Ground(Flat.X, Flat.Y, 0.0);
		const double Size = Horde.GetRadius(Index) / Hordespill::EnemyRadius;
		const double Phase = State.Variation * UE_DOUBLE_TWO_PI;
		const double PartSize = FMath::Min(Size, MaxPartSize);
		const double Height = Size * BodyHeight[static_cast<int32>(State.Kind)];
		// 1 for alle paa vanlig stoerrelse.
		const int32 More = Size > MaxPartSize ? FMath::Min(3, FMath::CeilToInt32(Size / MaxPartSize)) : 1;

		if (On.Burn > 0.f)
		{
			// Flammene krymper den siste biten, saa man ser at det snart er over.
			const double Strength = PartSize * (0.45 + 0.55 * FMath::Min(1.f, On.Burn / 0.8f)) * (Flames == 1 ? 1.35 : 1.0);
			const int32 AllFlames = More > 1 ? 3 * More : Flames;
			for (int32 Flame = 0; Flame < AllFlames; ++Flame)
			{
				const double Angle = Phase + UE_DOUBLE_TWO_PI * Flame / (3.0 * More);
				const double Flicker = 1.0 + 0.28 * FMath::Sin(Clock * (17.0 + 3.0 * Flame) + Phase * 5.0 + Flame * 2.1);
				const double Tall = (Flame % 3 == 0 ? 66.0 : 48.0) * Strength * Flicker;
				const FVector Foot = Ground + Around(Angle, AllFlames == 1 ? 0.0 : 22.0 * Size, 60.0 * Height);
				const FQuat Lean = LeanOut(Clock * 3.0 + Phase + Flame, 0.16);
				Push(Cones, Foot + FVector(0.0, 0.0, Tall * 0.5), FVector(34.0 * Strength, 34.0 * Strength, Tall), Lean, FlameOuter, 1.4f);
				// Gul kjerne med samme form, foran den oransje sett fra kameraet.
				if (!bMany) { Push(Cones, Foot + FVector(-9.0 * Strength, 0.0, Tall * 0.3), FVector(20.0 * Strength, 20.0 * Strength, Tall * 0.55), Lean, FlameInner, 2.0f); }
			}
		}
		if (On.Charges > 0)
		{
			// En kule per ladning, tett over hodet saa de ikke ser ut til aa hoere til naboen.
			for (int32 Charge = 0; Charge < On.Charges; ++Charge)
			{
				const double Angle = Clock * 4.0 + UE_DOUBLE_TWO_PI * Charge / (Horde.GetMaxCharges() - 1);
				const double Beat = 1.0 + 0.2 * FMath::Sin(Clock * 14.0 + Charge);
				Push(Balls, Ground + Around(Angle, 21.0 * PartSize, 88.0 * Height), FVector(25.0 * PartSize * Beat), FQuat::Identity, Charge % 2 == 0 ? PinkColor : LemonColor, 2.0f);
			}
		}
		if (On.Crush > 0.f)
		{
			// En svart kule over hodet, med lys skive. Den vokser naar fienden staar tett og tar mer skade.
			const double Heavy = static_cast<double>(FMath::Min(On.Crowd, CrushedRules::MaxNeighbours)) / CrushedRules::MaxNeighbours;
			const double Wide = (24.0 + 22.0 * Heavy) * PartSize * FMath::Min(1.f, On.Crush / 0.4f);
			const FVector Place = Ground + FVector(0.0, 0.0, 112.0 * Height + 4.0 * FMath::Sin(Clock * 4.0 + Phase));
			Push(Balls, Place, FVector(Wide), FQuat::Identity, VoidColor, 0.f);
			Push(Balls, Place, FVector(Wide * 1.8, Wide * 1.8, 3.5), LeanOut(Clock * 2.0 + Phase, 0.3), RimColor, 1.2f + 1.2f * static_cast<float>(Heavy));
		}
		if (On.Ink > 0.f)
		{
			// En roed traad rundt livet, som spretter ut og lyser hver gang skade deles, og blekk som drypper.
			const double Left = FMath::Min(1.f, On.Ink / 0.5f);
			const float Flash = On.InkFlash / InkedRules::FlashTime;
			const double Wide = (84.0 + 34.0 * Flash) * Size * Left;
			Push(Balls, Ground + FVector(0.0, 0.0, 46.0 * Height), FVector(Wide, Wide, 5.0 * PartSize), LeanOut(Phase, 0.24), CrimsonColor, 0.8f + 2.2f * Flash);
			const int32 AllBlots = Blots * More;
			for (int32 Blot = 0; Blot < AllBlots; ++Blot)
			{
				const double Fall = FMath::Frac(Clock * 0.7 + 0.37 * Blot + State.Variation);
				Push(Balls, Ground + Around(Phase + UE_DOUBLE_TWO_PI * Blot / AllBlots, 38.0 * Size, 74.0 * Height * (1.0 - Fall)), FVector(12.0, 12.0, 20.0) * (PartSize * Left), FQuat::Identity, InkColor, 0.f);
			}
		}
		if (On.Magnet > 0.f)
		{
			// Spisser av staal som staar rett ut fra kroppen og dirrer, med gnister mellom.
			const int32 AllShards = Shards * More;
			const double Strength = PartSize * FMath::Min(1.f, On.Magnet / 0.5f);
			for (int32 Shard = 0; Shard < AllShards; ++Shard)
			{
				const double Angle = Phase + UE_DOUBLE_TWO_PI * Shard / AllShards + 0.12 * FMath::Sin(Clock * 23.0 + Shard * 2.0);
				Push(Cones, Ground + Around(Angle, 50.0 * Size, 62.0 * Height), FVector(13.0 * Strength, 13.0 * Strength, 40.0 * Strength), LeanOut(Angle, UE_DOUBLE_HALF_PI), SteelColor, 0.5f);
				if (FMath::Sin(Clock * 19.0 + Shard * 2.7 + Phase) > 0.0) { Push(Balls, Ground + Around(Angle, 70.0 * Size, 62.0 * Height), FVector(13.0 * Strength), FQuat::Identity, SparkColor, 2.4f); }
			}
		}
		if (On.Echo > 0.f)
		{
			// En ring av lys som snurrer fortere og trekker seg sammen til ekkoet slaar.
			const double Closing = EchoRules::GetProgress(On.Echo);
			const int32 AllHours = Hours * More;
			const double Reach = (66.0 - 30.0 * Closing) * Size;
			for (int32 Hour = 0; Hour < AllHours; ++Hour)
			{
				const double Angle = Phase + Closing * Closing * 9.0 + UE_DOUBLE_TWO_PI * Hour / AllHours;
				const bool bHand = Hour == 0;
				Push(Balls, Ground + Around(Angle, Reach, 46.0 * Height), FVector((bHand ? 24.0 : 14.0) * PartSize), FQuat::Identity, bHand ? GoldColor : VioletColor, 1.2f + 1.2f * static_cast<float>(Closing));
			}
		}
		if (On.Soak > 0.f)
		{
			// Draaper som renner nedover kroppen. De blir faerre mot slutten, saa man ser at den toerker.
			const double Wet = FMath::Min(1.f, On.Soak / 1.f);
			const int32 AllDrops = More > 1 ? 5 * More : Drops;
			for (int32 Drop = 0; Drop < AllDrops; ++Drop)
			{
				const double Angle = Phase + UE_DOUBLE_TWO_PI * Drop / AllDrops;
				const double Fall = FMath::Frac(Clock * 1.1 + Phase + Drop * 0.37);
				const double Thick = 19.0 * PartSize * Wet * (1.0 - 0.6 * Fall);
				Push(Balls, Ground + Around(Angle, (34.0 + 14.0 * Fall) * Size, (86.0 - 78.0 * Fall) * Height), FVector(Thick, Thick, Thick * 1.7), FQuat::Identity, Drop % 2 == 0 ? FoamColor : WaterColor, 1.4f);
			}
		}
		if (On.Root > 0.f)
		{
			// Skyter opp av bakken og griper innover. Synker igjen rett foer den slipper.
			const double Up = FMath::Min(1.0, On.RootAge / 0.12) * FMath::Min(1.0, On.Root / 0.2);
			// Et skraatt baand av ranker rundt kroppen, saa det leses som at den er bundet.
			const int32 Knots = bMany && More == 1 ? 0 : 9 * More;
			for (int32 Knot = 0; Knot < Knots; ++Knot)
			{
				const double Angle = Phase + UE_DOUBLE_TWO_PI * Knot / Knots;
				const FVector Place = Around(Angle, 45.0 * Size, (34.0 + 13.0 * FMath::Sin(Angle * 2.0 + Phase)) * Size);
				Push(Balls, Ground + Place, FVector(13.0, 36.0, 13.0) * PartSize * Up, FQuat(FVector::UpVector, Angle), Knot % 3 == 0 ? BudColor : LeafColor, 0.8f);
			}
			const int32 AllVines = More > 1 ? 6 * More : Vines;
			// Rotfestet rett utenfor kroppen, ogsaa naar de er tynnere enn den.
			const double VineLean = 24.0 * PartSize;
			for (int32 Vine = 0; Vine < AllVines; ++Vine)
			{
				const double Angle = Phase + UE_DOUBLE_TWO_PI * Vine / AllVines;
				const double Tall = (Vine % 2 == 0 ? 74.0 : 56.0) * (More > 1 ? 0.5 * (Size + PartSize) : Size) * Up;
				Push(Cones, Ground + Around(Angle, 54.0 * Size, Tall * 0.42), FVector(24.0 * PartSize, 24.0 * PartSize, Tall), LeanOut(Angle, -0.55), Vine % 2 == 0 ? LeafColor : LeafLightColor, 0.8f);
				Push(Balls, Ground + Around(Angle, 54.0 * Size - VineLean, Tall * 0.92), FVector(20.0 * PartSize * Up), FQuat::Identity, Vine % 2 == 0 ? BudColor : CreamColor, 0.9f);
			}
		}
	}
}

void AEffectManager::DrawWaves()
{
	using namespace EffectLook;
	const FLinearColor PinkColor(Pink);
	// Tynn og lys, saa mange boelger paa en gang ikke dekker de rosa angrepene til Sound.
	const FLinearColor RingColor = FMath::Lerp(FLinearColor(Lemon), FLinearColor(Hordespill::Cream), 0.5f);
	for (const FWaveLook& Look : Waves)
	{
		const double Time = Look.Age / WaveTime;
		const double Out = 1.0 - FMath::Square(1.0 - Time);
		const double Radius = Look.Wave.GetRadius() * (0.15 + 0.85 * Out);
		const double Thick = (7.0 + 9.0 * Look.Wave.Strength) * (1.0 - Time * Time);
		const double Length = UE_DOUBLE_TWO_PI * Radius / WaveParts * 1.5;
		const FVector Center(Look.Wave.Position.X, Look.Wave.Position.Y, 40.0);
		for (int32 Part = 0; Part < WaveParts; ++Part)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Part / WaveParts;
			const FQuat Turn(FVector::UpVector, Angle);
			Push(Balls, Center + Around(Angle, Radius, 0.0), FVector(Thick, Length, Thick), Turn, RingColor, 1.8f);
			// Taggete krone, saa den skiller seg fra den jevne lydringen.
			if (Part % 4 == 0) { Push(Cones, Center + Around(Angle, Radius, Thick), FVector(Thick, Thick, Thick * 2.6), LeanOut(Angle, 0.5), PinkColor, 1.8f); }
		}
	}
}

void AEffectManager::DrawLeaps()
{
	using namespace EffectLook;
	const FLinearColor OuterColor = FMath::Lerp(FLinearColor(Hordespill::Red), FLinearColor(Hordespill::Orange), 0.6f);
	const FLinearColor InnerColor(Hordespill::Yellow);
	for (const FLeapLook& Look : Leaps)
	{
		const FVector From(Look.Leap.From.X, Look.Leap.From.Y, 50.0);
		const FVector To(Look.Leap.To.X, Look.Leap.To.Y, 50.0);
		const double Time = Look.Age / LeapTime;
		for (int32 Part = 0; Part < LeapParts; ++Part)
		{
			// En gnist med hale, i en bue over bakken.
			const double Along = Time * 1.3 - 0.075 * Part;
			if (Along < 0.0 || Along > 1.0) { continue; }
			const FVector Place = FMath::Lerp(From, To, Along) + FVector(0.0, 0.0, 110.0 * FMath::Sin(Along * UE_DOUBLE_PI));
			Push(Balls, Place, FVector(34.0 - 5.0 * Part), FQuat::Identity, Part == 0 ? InnerColor : OuterColor, Part == 0 ? 3.f : 2.f);
		}
	}
}

void AEffectManager::DrawBursts()
{
	using namespace EffectLook;
	const FLinearColor BudColor(Coral);
	const FLinearColor LeafColor(LeafLight);
	for (const FBurstLook& Look : Bursts)
	{
		const double Time = Look.Age / BurstTime;
		const double Out = 1.0 - FMath::Square(1.0 - Time);
		const double Fade = 1.0 - Time * Time;
		const FVector Center(Look.Center.X, Look.Center.Y, 30.0);
		for (int32 Part = 0; Part < BurstParts; ++Part)
		{
			// Blader og knopper som kastes ut til kanten av skaden og faller.
			const double Angle = UE_DOUBLE_TWO_PI * Part / BurstParts;
			const FVector Place = Center + Around(Angle, AwakeningRules::BurstRadius * Out, 80.0 * FMath::Sin(Time * UE_DOUBLE_PI));
			if (Part % 2 == 0) { Push(Balls, Place, FVector(26.0 * Fade), FQuat::Identity, BudColor, 1.4f); }
			else { Push(Cones, Place, FVector(20.0, 20.0, 52.0) * Fade, LeanOut(Angle, 1.2), LeafColor, 1.2f); }
		}
	}
}

void AEffectManager::DrawEchoes()
{
	using namespace EffectLook;
	const FLinearColor VioletColor(Violet);
	const FLinearColor GoldColor(PaleGold);
	for (const FEchoLook& Look : Echoes)
	{
		const double Time = Look.Age / EchoTime;
		const double Out = 1.0 - FMath::Square(1.0 - Time);
		const double Radius = Look.Echo.Radius * (0.8 + 1.5 * Out);
		const double Fade = 1.0 - Time;
		const FVector Center(Look.Echo.Position.X, Look.Echo.Position.Y, 45.0);
		for (int32 Part = 0; Part < EchoParts; ++Part)
		{
			// Streker som timene paa en urskive.
			const double Angle = UE_DOUBLE_TWO_PI * Part / EchoParts;
			const bool bLong = Part % 3 == 0;
			Push(Balls, Center + Around(Angle, Radius, 0.0), FVector((bLong ? 52.0 : 30.0) * Fade, 11.0 * Fade, 11.0 * Fade), FQuat(FVector::UpVector, Angle), bLong ? GoldColor : VioletColor, 2.0f);
		}
	}
}

void AEffectManager::DrawScrap(const FScrapSim& Scrap)
{
	using namespace EffectLook;
	const FLinearColor SteelColor(Steel);
	const FLinearColor SparkColor(Spark);
	for (const FScrap& Piece : Scrap.GetPieces())
	{
		const double Hop = FMath::Clamp(Piece.Age / FScrapSim::HopTime, 0.f, 1.f);
		const bool bFlying = Piece.Speed > 0.f;
		// Ligger paa bakken til noen trekker i det. Krymper bort hvis ingen gjoer det.
		const double High = 10.0 + 70.0 * FMath::Sin(Hop * UE_DOUBLE_PI) + (bFlying ? FMath::Min(40.0, Piece.Speed * 0.08) : 0.0);
		const double Left = bFlying ? 1.0 : FMath::Clamp((MagnetRules::ScrapLife - Piece.Age) / 0.5f, 0.f, 1.f);
		const double Yaw = bFlying ? FMath::Atan2(Piece.Velocity.Y, Piece.Velocity.X) : Piece.Variation * UE_DOUBLE_TWO_PI + Hop * 6.0;
		const FVector Place(Piece.Position.X, Piece.Position.Y, High);
		const FQuat Turn(FVector::UpVector, Yaw);
		Push(Balls, Place, FVector(bFlying ? 46.0 : 30.0, 15.0, 9.0) * Left, Turn, SteelColor, 0.6f);
		Push(Balls, Place, FVector(bFlying ? 70.0 : 13.0, 7.0, 13.0) * Left, Turn, SparkColor, 2.2f);
	}
}

void AEffectManager::DrawFlowers()
{
	using namespace EffectLook;
	const FLinearColor LeafColor(Leaf);
	const FLinearColor Center(Hordespill::Yellow);
	for (const FFlower& Flower : Flowers.GetFlowers())
	{
		const double Size = FFlowerSim::GetSize(Flower) * (0.8 + 0.25 * Flower.Variation);
		if (Size <= 0.01) { continue; }
		const FLinearColor Petal = Flower.Variation < 0.5f ? FLinearColor(Coral) : FLinearColor(Hordespill::Cream);
		const double Turn = Flower.Variation * UE_DOUBLE_TWO_PI + 0.12 * FMath::Sin(Clock * 1.6 + Flower.Variation * 9.0);
		const FVector Ground(Flower.Position.X, Flower.Position.Y, 0.0);
		const FVector Head = Ground + FVector(0.0, 0.0, 30.0 * Size);
		Push(Cones, Ground + FVector(0.0, 0.0, 15.0 * Size), FVector(11.0, 11.0, 32.0) * Size, FQuat::Identity, LeafColor, 0.1f);
		for (int32 Index = 0; Index < Petals; ++Index)
		{
			const double Angle = Turn + UE_DOUBLE_TWO_PI * Index / Petals;
			// Kronbladene er lange utover, flate, og loeftet litt i tuppen.
			const FQuat Rotation = FQuat(FVector::UpVector, Angle) * FQuat(FVector::RightVector, -0.3);
			Push(Balls, Head + Around(Angle, 17.0 * Size, 3.0 * Size), FVector(30.0, 20.0, 7.0) * Size, Rotation, Petal, 0.6f);
		}
		Push(Balls, Head + FVector(0.0, 0.0, 5.0 * Size), FVector(15.0, 15.0, 10.0) * Size, FQuat::Identity, Center, 0.8f);
	}
}

void AEffectManager::DrawWildfire(const FWildfireSim& Wildfire)
{
	using namespace EffectLook;
	const FLinearColor FlameOuter = FMath::Lerp(FLinearColor(Hordespill::Red), FLinearColor(Hordespill::Orange), 0.6f);
	const FLinearColor FlameInner(Hordespill::Yellow);
	const FLinearColor PetalColor(Coral);
	for (const FBurningFlower& Fire : Wildfire.GetBurning())
	{
		const double Phase = FMath::Frac(Fire.Id * 0.618034) * UE_DOUBLE_TWO_PI;
		// Blaffer opp, og dabber av den siste biten.
		const double Strength = FMath::Min(1.f, Fire.Age / 0.15f) * FMath::Clamp((WildfireRules::BurnTime - Fire.Age) / 0.6f, 0.f, 1.f);
		const FVector Ground(Fire.Position.X, Fire.Position.Y, 0.0);
		// Flat glo viser hvor det er farlig for fiendene.
		Push(Balls, Ground + FVector(0.0, 0.0, 1.0), FVector(120.0, 120.0, 6.0) * Strength, FQuat::Identity, FlameOuter, 0.6f);
		for (int32 Flame = 0; Flame < 3; ++Flame)
		{
			const double Angle = Phase + UE_DOUBLE_TWO_PI * Flame / 3.0;
			const double Tall = (Flame == 0 ? 96.0 : 66.0) * Strength * (1.0 + 0.25 * FMath::Sin(Clock * (16.0 + 3.0 * Flame) + Phase * 5.0));
			Push(Cones, Ground + Around(Angle, 20.0, Tall * 0.5), FVector(38.0 * Strength, 38.0 * Strength, Tall), LeanOut(Clock * 3.0 + Phase + Flame, 0.18), Flame == 0 ? FlameInner : FlameOuter, 1.7f);
		}
		// Kronblader som loeftes av varmen, saa den ikke ligner paa vanlig ild.
		for (int32 Petal = 0; Petal < 3; ++Petal)
		{
			const double Rise = FMath::Frac(Clock * 0.7 + Phase + Petal / 3.0);
			Push(Balls, Ground + Around(Phase + Petal * 2.1 + Rise * 3.0, 30.0 + 26.0 * Rise, 40.0 + 130.0 * Rise), FVector(17.0, 11.0, 5.0) * (Strength * (1.0 - Rise)), FQuat(FVector::UpVector, Clock * 4.0 + Petal), PetalColor, 1.5f);
		}
	}
}

void AEffectManager::DrawSteam(const FSteamSim& Steam)
{
	using namespace EffectLook;
	// Kald blaa nederst og hvit paa toppen, saa den ikke ligner paa roeyk.
	const FLinearColor Low = FMath::Lerp(FLinearColor(Water), FLinearColor(Foam), 0.55f);
	const FLinearColor High = FMath::Lerp(FLinearColor(Foam), FLinearColor::White, 0.6f);
	constexpr int32 Edge = 12;
	constexpr int32 Rising = 10;
	for (const FSteamCloud& Cloud : Steam.GetClouds())
	{
		const double Shown = Cloud.GetShown();
		const double Phase = FMath::Frac((Cloud.Position.X + 3.f * Cloud.Position.Y) * 0.00618034) * UE_DOUBLE_TWO_PI;
		const FVector Ground(Cloud.Position.X, Cloud.Position.Y, 0.0);
		// Lave dotter langs kanten viser hvor langt den naar.
		for (int32 Index = 0; Index < Edge; ++Index)
		{
			const double Angle = Phase + UE_DOUBLE_TWO_PI * Index / Edge + Clock * 0.35;
			const double Size = (36.0 + 10.0 * FMath::Sin(Clock * 3.0 + Index * 2.4)) * Shown;
			Push(Balls, Ground + Around(Angle, (SteamRules::Radius - 18.0) * (0.4 + 0.6 * Shown), 10.0), FVector(Size, Size, Size * 0.6), FQuat::Identity, Low, 0.6f);
		}
		// Dotter som stiger og krymper. Luft mellom dem, saa fiendene inni synes.
		for (int32 Index = 0; Index < Rising; ++Index)
		{
			const double Rise = FMath::Frac(Clock * 0.75 + Phase + Index * 0.618034);
			const double Angle = Phase + Index * 2.399963 + Rise * 1.2;
			const double Out = (SteamRules::Radius - 40.0) * FMath::Sqrt((Index + 0.5) / Rising) * Shown;
			const double Size = 52.0 * FMath::Sin(UE_DOUBLE_PI * FMath::Min(1.0, 0.12 + Rise)) * Shown;
			Push(Balls, Ground + Around(Angle, Out, 20.0 + 190.0 * Rise), FVector(Size, Size, Size * 0.85), FQuat::Identity, FMath::Lerp(Low, High, static_cast<float>(Rise)), 0.7f);
		}
	}
}

void AEffectManager::Push(FPool& Pool, const FVector& Location, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float Glow)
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

void AEffectManager::Flush(FPool& Pool)
{
	for (int32 Index = Pool.Used; Index < Pool.LastUsed; ++Index) { Pool.Transforms[Index] = EffectLook::Hidden; }
	const int32 Changed = FMath::Max(Pool.Used, Pool.LastUsed);
	Pool.LastUsed = Pool.Used;
	if (Changed == 0) { return; }
	Pool.Mesh->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(Pool.Transforms.GetData(), Changed), false, false, true);
	if (Pool.Used > 0)
	{
		Pool.Mesh->SetCustomData(0, Pool.Used - 1, TConstArrayView<float>(Pool.Data.GetData(), Pool.Used * Hordespill::ToonCustomDataFloats), false);
	}
}
