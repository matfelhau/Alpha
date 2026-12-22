#include "MeadowManager.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Texture2D.h"
#include "Fiender/MonsterSim.h"
#include "HordeGameMode.h"
#include "HordeManager.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "LandskapActor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TextureResource.h"

namespace MeadowLook
{
	/** Gresset selv er det meste av ilden (M_Gress). Kjeglene er bare enkelte tunger som stikker opp. */
	constexpr int32 ConesPerCell = 1;
	constexpr double TongueShare = 0.45;
	/** Teksturen glattes mellom rutene, saa dette er nok. */
	constexpr float TextureInterval = 1.f / 20.f;
	constexpr float BurnInterval = 0.2f;
	/** Flammene er lavere enn en vanlig fiende, og helt lave ved spilleren. */
	constexpr double FlameHeight = 44.0;
	constexpr double PlayerClear = 170.0;
	/** Saa bredt felt rundt et varsel holdes fritt for flammer. */
	constexpr float LaneClear = 130.f;
	constexpr float BossCalm = 0.5f;
}

AMeadowManager::AMeadowManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	ConeMesh = FInstancePool::Make(*this, TEXT("GressFlammer"));
}

void AMeadowManager::BeginPlay()
{
	Super::BeginPlay();
	// -HordeUtenEng: maal hva ilden i gresset koster.
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	bHasGrass = GameMode && Cast<ALandskapActor>(GameMode->GetArena()) && !FParse::Param(FCommandLine::Get(), TEXT("HordeUtenEng"));
	if (!bHasGrass) { return; }

	Cones.SetUp(ConeMesh, TEXT("/Engine/BasicShapes/Cone.Cone"), Meadow::MaxBurning * MeadowLook::ConesPerCell);
	Sim.SetGrass([](const FVector2f& Position) { return Landskap::Path(Position.X, Position.Y) < 0.5f; });
	Texture = UTexture2D::CreateTransient(Meadow::GridSize, Meadow::GridSize, PF_B8G8R8A8);
	Texture->SRGB = false;
	Texture->Filter = TF_Bilinear;
	Texture->AddressX = TA_Clamp;
	Texture->AddressY = TA_Clamp;
	Texture->UpdateResource();
}

void AMeadowManager::ResetForRun()
{
	Sim.Reset(++RunSeed);
	BurnClock = 0.f;
	bTextureDirty = true;
}

void AMeadowManager::SetActorHiddenInGame(bool bNewHidden)
{
	if (bNewHidden == IsHidden()) { return; }
	Super::SetActorHiddenInGame(bNewHidden);
	bTextureDirty = true;
	if (bHasGrass) { SendTexture(); }
}

void AMeadowManager::Strike(const FVector2f& Center, float Radius, EHordeEffect Effect, int32 Heat)
{
	if (bHasGrass && Effect == EHordeEffect::Burning) { Sim.Ignite(Center, Radius, Heat); }
}

void AMeadowManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bHasGrass) { return; }
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Ildri || !Horde) { return; }
	if (!bLinked)
	{
		bLinked = true;
		AddTickPrerequisiteActor(Horde);
		if (ALandskapActor* Land = Cast<ALandskapActor>(GameMode->GetArena())) { Land->SetMeadowTexture(Texture); }
	}

	Clock = FMath::Fmod(Clock + DeltaSeconds, 1000.f);
	bTextureDirty |= Sim.GetActive().Num() > 0;
	Sim.Step(DeltaSeconds);

	BurnClock += DeltaSeconds;
	if (BurnClock >= MeadowLook::BurnInterval)
	{
		BurnClock = 0.f;
		if (!GameMode->IsRunOver()) { BurnEnemies(*Horde); }
	}
	FindWarnings(*Horde);
	DrawFlames(FVector2f(FVector2D(Ildri->GetActorLocation())));

	TextureClock += DeltaSeconds;
	if (bTextureDirty && TextureClock >= MeadowLook::TextureInterval) { SendTexture(); }
}

void AMeadowManager::BurnEnemies(AHordeManager& Horde) const
{
	if (Sim.GetBurningCount() == 0) { return; }
	FHordeSim& Enemies = Horde.GetSim();
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		if (Sim.IsBurning(Enemies.GetPosition(Index))) { Enemies.ApplyEffect(Index, EHordeEffect::Burning); }
	}
}

void AMeadowManager::FindWarnings(const AHordeManager& Horde)
{
	Lanes.Reset();
	Calm = 1.f;
	if (Sim.GetBurningCount() == 0) { return; }
	const FHordeSim& Enemies = Horde.GetSim();
	for (const EHordeKind Boss : { EHordeKind::Bellwether, EHordeKind::MotherLantern })
	{
		if (Enemies.GetAliveCount(Boss) > 0) { Calm = MeadowLook::BossCalm; }
	}
	if (Enemies.GetAliveCount(EHordeKind::Lancer) == 0) { return; }
	for (int32 Index = 0; Index < Enemies.Num(); ++Index)
	{
		const FHordeEnemyState& State = Enemies.GetState(Index);
		if (State.Kind == EHordeKind::Lancer && Enemies.IsAlive(Index) && FMonsterSim::IsAiming(State)) { Lanes.Add({ Enemies.GetPosition(Index), State.Aim }); }
	}
}

float AMeadowManager::GetShown(const FVector2f& Position) const
{
	for (const FLane& Lane : Lanes)
	{
		if (FMeadowSim::DistanceToLane(Position, Lane.Start, Lane.Way) < MeadowLook::LaneClear) { return 0.f; }
	}
	return Calm;
}

void AMeadowManager::DrawFlames(const FVector2f& Player)
{
	// Gyllen og svakere enn Trail og Burning, saa evnene og fiendene er det som lyser mest.
	const FLinearColor Outer = FMath::Lerp(FLinearColor(Hordespill::Orange), FLinearColor(Hordespill::Gold), 0.5f);
	const FLinearColor Inner(Hordespill::Yellow);
	Cones.Begin();
	for (const int32 Cell : Sim.GetActive())
	{
		if (Sim.GetFlame(Cell) <= 0.02f) { continue; }
		const FVector2f Center = FMeadowSim::CellCenter(Cell);
		const float Flame = Sim.GetFlame(Cell) * GetShown(Center);
		if (Flame <= 0.02f) { continue; }
		const double Near = FMath::Clamp(FVector2f::Distance(Center, Player) / MeadowLook::PlayerClear, 0.3, 1.0);
		for (int32 Part = 0; Part < MeadowLook::ConesPerCell; ++Part)
		{
			// Fast tilfeldig plass per rute, saa flammene ikke hopper.
			const double Seed = FMath::Abs(FMath::Frac(FMath::Sin(Cell * 12.9898 + Part * 78.233) * 43758.5453));
			if (FMath::Frac(Seed * 5.17) > MeadowLook::TongueShare) { continue; }
			const double Angle = UE_DOUBLE_TWO_PI * (Seed + Part / static_cast<double>(MeadowLook::ConesPerCell));
			const double Flicker = 1.0 + 0.3 * FMath::Sin(Clock * (15.0 + 5.0 * Seed) + Cell * 1.7 + Part);
			const double Tall = MeadowLook::FlameHeight * (0.65 + 0.5 * Seed) * Flame * Near * Flicker;
			const double Wide = 28.0 * FMath::Sqrt(Flame) * (0.7 + 0.5 * Seed);
			const bool bInner = Seed < 0.5;
			const FVector Foot = FVector(Center.X, Center.Y, 0.0) + ElementLook::Around(Angle, 12.0 + 48.0 * FMath::Frac(Seed * 7.31), 0.0);
			Cones.Push(Foot + FVector(0.0, 0.0, Tall * 0.5), FVector(Wide, Wide, Tall), ElementLook::LeanOut(0.64, 0.22 + 0.1 * FMath::Sin(Clock * 4.0 + Cell)), bInner ? Inner : Outer, bInner ? 0.8f : 0.5f);
		}
	}
	Cones.Flush();
}

void AMeadowManager::SendTexture()
{
	TextureClock = 0.f;
	bTextureDirty = false;
	if (!Texture || !Texture->GetResource()) { bTextureDirty = true; return; }
	constexpr int32 Count = Meadow::GridSize * Meadow::GridSize;
	// Render-traaden leser dette senere og frigjoer det selv.
	FColor* Pixels = new FColor[Count];
	for (int32 Cell = 0; Cell < Count; ++Cell) { Pixels[Cell] = FColor(0, 0, 0, 255); }
	if (!IsHidden())
	{
		for (const int32 Cell : Sim.GetActive())
		{
			Pixels[Cell].R = static_cast<uint8>(FMath::RoundToInt32(Sim.GetBurnt(Cell) * 255.f));
			Pixels[Cell].G = static_cast<uint8>(FMath::RoundToInt32(Sim.GetFlame(Cell) * GetShown(FMeadowSim::CellCenter(Cell)) * 255.f));
		}
	}
	if (const AHordeGameMode* GameMode = AHordeGameMode::Get(this))
	{
		if (ALandskapActor* Land = Cast<ALandskapActor>(GameMode->GetArena()))
		{
			Land->UpdateFlowers([this](const FVector2f& Position)
			{
				const int32 Cell = IsHidden() ? INDEX_NONE : FMeadowSim::CellAt(Position);
				return Cell == INDEX_NONE ? 0.f : Sim.GetBurnt(Cell);
			});
		}
	}
	FUpdateTextureRegion2D* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, Meadow::GridSize, Meadow::GridSize);
	Texture->UpdateTextureRegions(0, 1, Region, Meadow::GridSize * sizeof(FColor), sizeof(FColor), reinterpret_cast<uint8*>(Pixels),
		[](uint8* Data, const FUpdateTextureRegion2D* Regions)
		{
			delete[] reinterpret_cast<FColor*>(Data);
			delete Regions;
		});
}
