#include "MeadowManager.h"

#include "Components/SceneComponent.h"
#include "Engine/Texture2D.h"
#include "Evner/EffektFlate.h"
#include "Evner/EffektForm.h"
#include "Fiender/MonsterSim.h"
#include "HordeGameMode.h"
#include "HordeManager.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "LandskapActor.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ProceduralMeshComponent.h"
#include "TextureResource.h"

namespace MeadowLook
{
	/** Teksturen glattes mellom rutene, saa dette er nok. */
	constexpr float TextureInterval = 1.f / 20.f;
	constexpr float BurnInterval = 0.2f;
	/** Saa bredt felt rundt et varsel holdes fritt for flammer. */
	constexpr float LaneClear = 130.f;
	constexpr float BossCalm = 0.5f;
	/** Litt mer enn det som synes paa skjermen. */
	constexpr float FlameReach = 2000.f;
}

AMeadowManager::AMeadowManager()
	: Form(EffektForm::FrontRows)
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	FlameMesh = EffektFlate::Make(*this, TEXT("Flammer"));
}

void AMeadowManager::BeginPlay()
{
	Super::BeginPlay();
	// -HordeUtenEng: maal hva ilden i gresset koster.
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	bHasGrass = GameMode && Cast<ALandskapActor>(GameMode->GetArena()) && !FParse::Param(FCommandLine::Get(), TEXT("HordeUtenEng"));
	if (!bHasGrass) { return; }

	Sim.SetGrass([](const FVector2f& Position) { return Landskap::Path(Position.X, Position.Y) < 0.5f; });
	FlameMaterial = EffektFlate::LoadMaterial();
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

void AMeadowManager::HitGrass(const AHordeGameMode& GameMode, const FVector& Location, EHordeEffect Effect)
{
	if (AMeadowManager* Meadow = GameMode.GetMeadow()) { Meadow->Strike(FVector2f(FVector2D(Location)), Hordespill::EnemyRadius, Effect, HitHeat); }
}

void AMeadowManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bHasGrass) { return; }
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Horde) { return; }
	if (!bLinked)
	{
		bLinked = true;
		AddTickPrerequisiteActor(Horde);
		if (ALandskapActor* Land = Cast<ALandskapActor>(GameMode->GetArena())) { Land->SetMeadowTexture(Texture); }
	}

	bTextureDirty |= Sim.GetActive().Num() > 0;
	Sim.Step(DeltaSeconds);

	BurnClock += DeltaSeconds;
	if (BurnClock >= MeadowLook::BurnInterval)
	{
		BurnClock = 0.f;
		if (!GameMode->IsRunOver()) { BurnEnemies(*Horde); }
	}
	TextureClock += DeltaSeconds;
	const bool bSend = TextureClock >= MeadowLook::TextureInterval;
	if (bSend)
	{
		TextureClock = 0.f;
		// Gaar gjennom hele horden, saa ikke i hvert bilde. Flammene bruker det siste svaret.
		FindWarnings(*Horde);
	}
	const AIldriPawn* Ildri = GameMode->GetIldri();
	DrawFlames(Ildri ? Ildri->GetActorLocation() : FVector::ZeroVector, DeltaSeconds);

	if (bSend && bTextureDirty) { SendTexture(); }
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

void AMeadowManager::DrawFlames(const FVector& Near, float DeltaSeconds)
{
	if (Sim.GetBurningCount() == 0 && !FlameMesh->IsVisible()) { return; }
	Clock += DeltaSeconds;
	Sim.GetFlames(FVector2f(FVector2D(Near)), MeadowLook::FlameReach, EffektForm::MaxFront, Flames);
	for (FMeadowFlame& Flame : Flames) { Flame.Strength *= GetShown(Flame.Place); }
	Form.Begin(EffektFlate::GetEye(*GetWorld()));
	EffektForm::DrawFront(Form, Flames, Clock);
	Form.End();
	EffektFlate::Show(*FlameMesh, Form, FlameMaterial);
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
			const float Flame = Sim.GetFlame(Cell);
			if (Flame > 0.f) { Pixels[Cell].G = static_cast<uint8>(FMath::RoundToInt32(Flame * GetShown(FMeadowSim::CellCenter(Cell)) * 255.f)); }
			Pixels[Cell].B = static_cast<uint8>(FMath::RoundToInt32(Sim.GetAge(Cell) * 255.f));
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
