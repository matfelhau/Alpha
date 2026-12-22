#include "ChordManager.h"

#include "AbilityManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HordeGameMode.h"
#include "HordeManager.h"
#include "HordeRoster.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "LandskapActor.h"
#include "Materials/MaterialInterface.h"
#include "Upgrades/HordeUpgrades.h"

namespace ChordLook
{
	const FName Ability(TEXT("PowerChord"));
	const FName DropAbility(TEXT("Drop"));
	const FColor Pink(0xFF, 0x2E, 0x9A);
	const FColor Lemon(0xFF, 0xE8, 0x3C);

	/** De vanlige, ekkoene i Wall of Sound, dobbel ring, og Encore to ganger paa rad. */
	constexpr int32 MaxRings = 30;
	constexpr int32 Segments = 72;
	/** Per segment: en flat bit av ringen og en stav. */
	constexpr int32 PartsPerSegment = 2;
	constexpr int32 BeatSegments = 40;
	constexpr float BeatRadius = 105.f;
	constexpr float BeatStart = 260.f;
	constexpr int32 MaxParts = MaxRings * Segments * PartsPerSegment + 2 * BeatSegments;
	constexpr float Lift = 34.f;
	constexpr float HitKick = 0.05f;
	constexpr float KillKick = 0.14f;
	constexpr float DropKick = 0.12f;
	constexpr float EncoreKick = 0.45f;
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
}

AChordManager::AChordManager()
{
	PrimaryActorTick.bCanEverTick = true;
	Bars = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Lydring"));
	SetRootComponent(Bars);
	Bars->SetMobility(EComponentMobility::Movable);
	Bars->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bars->SetGenerateOverlapEvents(false);
	Bars->SetCanEverAffectNavigation(false);
	Bars->SetCastShadow(false);
	Bars->bDisableCollision = true;
	Bars->bReceivesDecals = false;
	Bars->bAffectDistanceFieldLighting = false;
	Bars->bAffectDynamicIndirectLighting = false;
}

void AChordManager::BeginPlay()
{
	Super::BeginPlay();
	if (UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))) { Bars->SetStaticMesh(Cube); }
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath)) { Bars->SetMaterial(0, Material); }
	Transforms.Init(ChordLook::Hidden, ChordLook::MaxParts);
	Data.Init(0.f, ChordLook::MaxParts * Hordespill::ToonCustomDataFloats);
	Bars->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Bars->AddInstances(Transforms, false, false, false);
}

void AChordManager::ResetForRun()
{
	Sim.Reset();
	Rhythm.Reset();
	Drop.Reset();
	HitFlash = 0.f;
	MissFlash = 0.f;
	bShowBeat = false;
	Draw();
}

void AChordManager::PressDrop()
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (!GameMode) { return; }
	switch (Drop.Press(GameMode->GetBeat(), GetWorld()->GetDeltaSeconds()))
	{
	case EDropPress::Hit:
		HitFlash = 1.f;
		if (AIldriPawn* Ildri = GameMode->GetIldri()) { Ildri->AddCameraKick(ChordLook::DropKick); }
		break;
	case EDropPress::Miss: MissFlash = 1.f; break;
	case EDropPress::Forgiven: MissFlash = 0.5f; break;
	case EDropPress::Again: break;
	}
}

void AChordManager::PlayEncore()
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	if (Sim.Encore() > 0 && Ildri) { Ildri->AddCameraKick(ChordLook::EncoreKick); }
}

void AChordManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Ildri || !Horde) { return; }
	if (!bLinked)
	{
		// Etter takten, spilleren og horden.
		bLinked = true;
		AddTickPrerequisiteActor(GameMode);
		AddTickPrerequisiteActor(Ildri);
		AddTickPrerequisiteActor(Horde);
		// Et trykk paa slaget skal gjelde ringen som slaas i samme bilde.
		if (GameMode->GetAbilities()) { AddTickPrerequisiteActor(GameMode->GetAbilities()); }
	}

	const FChordSettings& Settings = Sim.GetSettings();
	const FUpgradeFactors& Factors = GameMode->GetFactors();
	const float Knockback = Settings.Knockback * GameMode->GetUpgrades()->GetWeapon().GetKnockback();
	bool bHit = false;
	bool bKilled = false;
	auto Strike = [&](FChordRing& Ring, float Radius)
	{
		Horde->HitInCircle(FVector(FVector2D(Ring.Center), 0.0), Radius, Sim.GetDamage(Factors, Ring.Power), Knockback, EHordeEffect::Resonance, Ring.Struck, [&](const FHordeHit& Hit)
		{
			bHit = true;
			bKilled |= Hit.bKilled;
			if (Ring.Stop > 0.f && !Hit.bKilled) { Horde->GetSim().Stop(Hit.Index, Ring.Stop); }
		}, Ring.Source);
	};
	Sim.Step(DeltaSeconds, Strike);

	const FBeatClock& Beat = GameMode->GetBeat();
	const bool bFighting = Ildri->IsAlive() && !GameMode->IsRunOver();
	bShowBeat = bFighting && UHordeSelection::HasAbility(this, ChordLook::DropAbility);
	HitFlash = FMath::Max(0.f, HitFlash - DeltaSeconds * 5.f);
	MissFlash = FMath::Max(0.f, MissFlash - DeltaSeconds * 3.f);
	if (bShowBeat && Drop.Step(DeltaSeconds, Beat)) { MissFlash = 1.f; }
	if (bFighting && UHordeSelection::HasAbility(this, ChordLook::Ability))
	{
		Ildri->SetTimeToCast(Beat.GetTimeToNext());
		Rhythm.Advance(Beat, Factors.AttackSpeed, [&](int32 BeatsBack, float Age)
		{
			const FWeaponAttack Attack = GameMode->GetUpgrades()->GetWeapon().NextAttack(Drop.IsFull());
			Sim.Play(FVector2f(FVector2D(Ildri->GetActorLocation())), Beat.GetBeat() - BeatsBack, Age, Factors.Area * Attack.Area * Drop.GetArea(), Drop.GetDamage() * Attack.Damage * GameMode->RollCrit(), Drop.GetStop());
			Sim.PlayEchoes(Attack.Echoes, FusionRules::EchoDelay, FusionRules::EchoDamage);
			Sim.PlayDouble(Age);
			Ildri->NotifyCast(FVector::ZeroVector);
		});
	}
	if (bHit) { Ildri->AddCameraKick(bKilled ? ChordLook::KillKick : ChordLook::HitKick); }
	Draw();
}

void AChordManager::Draw()
{
	using namespace ChordLook;
	if (Transforms.Num() == 0) { return; }
	Used = 0;
	// Foerst, saa den alltid faar plass.
	if (bShowBeat) { DrawBeat(); }

	for (const FChordRing& Ring : Sim.GetRings())
	{
		if (!FChordSim::HasStarted(Ring)) { continue; }
		const float Radius = Sim.GetRadius(Ring);
		const float Fade = Sim.GetFade(Ring);
		const bool bEven = Ring.Beat % 2 == 0;
		const FLinearColor Main(bEven ? Pink : Lemon);
		const FLinearColor Second(bEven ? Lemon : Pink);
		const double Length = UE_DOUBLE_TWO_PI * Radius / Segments * 1.12;
		// Kjeden synes paa ringen: tykkere, hoeyere og lysere.
		const double Strong = 1.0 + 0.9 * (Ring.Power - 1.0);
		const float Bright = 0.9f * FMath::Max(0.f, Ring.Power - 1.f);
		for (int32 Index = 0; Index < Segments; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Index / Segments;
			const FVector Out(FMath::Cos(Angle), FMath::Sin(Angle), 0.0);
			const FQuat Turn(FVector::UpVector, Angle);
			FVector Location = FVector(FVector2D(Ring.Center), 0.0) + Out * Radius;
			Location.Z = Landskap::Height(static_cast<float>(Location.X), static_cast<float>(Location.Y)) + Lift;
			Push(FTransform(Turn, Location, FVector(16.0 * Strong * Fade, Length, 7.0 * Strong * Fade) / 100.0), Main, 1.8f + Bright);
			if (Index % 2 != 0) { continue; }
			// Ulik hoeyde rundt ringen, og nytt moenster hvert slag.
			const double Wave = 0.5 + 0.5 * FMath::Sin(Index * 1.9 + Ring.Beat * 2.3) * FMath::Sin(Index * 0.7 + Ring.Age * 22.0);
			const double Tall = (18.0 + 62.0 * Wave) * Strong * Fade;
			Push(FTransform(Turn, Location + FVector(0.0, 0.0, Tall * 0.5) - Out * 16.0, FVector(6.0 * Fade, Length * 0.55, Tall) / 100.0), Second, 1.4f + Bright);
		}
	}
	for (int32 Index = Used; Index < LastDrawn; ++Index) { Transforms[Index] = Hidden; }
	const int32 Changed = FMath::Max(Used, LastDrawn);
	LastDrawn = Used;
	if (Changed == 0) { return; }
	Bars->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(Transforms.GetData(), Changed), false, false, true);
	if (Used > 0) { Bars->SetCustomData(0, Used - 1, TConstArrayView<float>(Data.GetData(), Used * Hordespill::ToonCustomDataFloats), false); }
}

void AChordManager::Push(const FTransform& Transform, const FLinearColor& Color, float Glow)
{
	if (Used >= ChordLook::MaxParts) { return; }
	Transforms[Used] = Transform;
	float* Values = &Data[Used * Hordespill::ToonCustomDataFloats];
	Values[0] = Color.R;
	Values[1] = Color.G;
	Values[2] = Color.B;
	Values[3] = 0.f;
	Values[4] = Glow;
	++Used;
}

void AChordManager::DrawBeat()
{
	using namespace ChordLook;
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	if (!Ildri) { return; }
	const FBeatClock& Beat = GameMode->GetBeat();
	const FVector Body = Ildri->GetActorLocation();
	const FVector Ground(Body.X, Body.Y, Landskap::Height(static_cast<float>(Body.X), static_cast<float>(Body.Y)) + 8.0);
	auto Ring = [&](double Radius, double Width, const FLinearColor& Color, float Glow)
	{
		const double Length = UE_DOUBLE_TWO_PI * Radius / BeatSegments * 1.12;
		for (int32 Index = 0; Index < BeatSegments; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Index / BeatSegments;
			Push(FTransform(FQuat(FVector::UpVector, Angle), Ground + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Radius, FVector(Width, Length, 4.0) / 100.0), Color, Glow);
		}
	};
	// Den faste ringen blir gulere jo lengre kjeden er, og moerk naar den brytes.
	FLinearColor Mark = FMath::Lerp(FLinearColor(Hordespill::Cream), FLinearColor(Lemon), Drop.GetShare());
	Mark = FMath::Lerp(Mark, FLinearColor(Hordespill::Navy), MissFlash);
	Ring(BeatRadius * (1.0 + 0.25 * HitFlash), 7.0 + 7.0 * Drop.GetShare() + 12.0 * HitFlash, Mark, (0.6f + 1.4f * Drop.GetShare() + 1.5f * HitFlash) * (1.f - MissFlash));
	const double Left = Beat.GetTimeToNext() / Beat.GetBeatLength();
	Ring(FMath::Lerp(BeatRadius, BeatStart, Left), 3.0 + 6.0 * (1.0 - Left), FLinearColor(Pink), 1.6f);
}
