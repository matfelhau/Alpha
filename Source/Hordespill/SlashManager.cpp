#include "SlashManager.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "AbilityManager.h"
#include "ElementEffects.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "HordeGameMode.h"
#include "HordeManager.h"
#include "HordeRoster.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Meadow/MeadowManager.h"
#include "ProceduralMeshComponent.h"
#include "Talents/TalentEffects.h"
#include "Upgrades/HordeUpgrades.h"

namespace SlashLook
{
	constexpr int32 Segments = 64;
	/** Flaten gaar fra saa langt inne og ut til rekkevidden. Formen paa buen lages i M_Bue. */
	constexpr float InnerShare = 0.4f;
	constexpr float Glow = 1.5f;
	constexpr int32 PetalCount = 90;
	const FName Reap(TEXT("Reap"));
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
	/** Det tunge sveipet gaar paa skraa, saa mye over og under midten. */
	constexpr float HeavyTilt = 45.f;
	/** Saa tykk er boelgen fra First Light. */
	constexpr float WaveThickness = 150.f;
	constexpr float HitKick = 0.06f;
	constexpr float KillKick = 0.15f;
	constexpr float HeavyKick = 0.1f;

	FLinearColor ColorOf(EHordeElement Element)
	{
		switch (Element)
		{
		case EHordeElement::Sound: return FLinearColor(FColor(0xFF, 0x4F, 0xA8));
		case EHordeElement::Bloom: return FLinearColor(FColor(0xC6, 0xFF, 0x7A));
		case EHordeElement::Water: return FLinearColor(FColor(0x4A, 0xB8, 0xFF));
		case EHordeElement::Time: return FLinearColor(FColor(0xA5, 0x7B, 0xFF));
		case EHordeElement::Gravity: return FLinearColor(FColor(0x4B, 0x2F, 0xA6));
		case EHordeElement::Ink: return FLinearColor(FColor(0xB0, 0x16, 0x22));
		case EHordeElement::Magnetism: return FLinearColor(FColor(0x4F, 0xEA, 0xD2));
		default: return FLinearColor(Hordespill::Orange);
		}
	}

	/** Lager flaten foerste gang, og flytter den siden. Edge gir retningen, loeftet og plassen i M_Bue langs buen, 0..1. */
	struct FArcEdge { float Angle; float Lift; float Place; };
	void DrawArc(UProceduralMeshComponent* Mesh, UMaterialInterface* Material, const FVector& Base, double Inner, double Outer, const FLinearColor& Color, TFunctionRef<FArcEdge(float)> GetEdge)
	{
		const bool bBuilt = Mesh->GetNumSections() > 0;
		// Punktfargene lagres som kvadratrot, alfa er glow / 4.
		const FColor Tint = FLinearColor(FMath::Sqrt(Color.R), FMath::Sqrt(Color.G), FMath::Sqrt(Color.B), Glow / 4.f).ToFColor(false);
		TArray<FVector> Vertices;
		TArray<FVector2D> Coordinates;
		TArray<int32> Triangles;
		for (int32 Index = 0; Index <= Segments; ++Index)
		{
			const FArcEdge Edge = GetEdge(static_cast<float>(Index) / Segments);
			const FVector Out(FMath::Cos(Edge.Angle), FMath::Sin(Edge.Angle), 0.0);
			const FVector Lift(0.0, 0.0, Edge.Lift);
			Vertices.Add(Base + Lift + Out * Inner);
			Vertices.Add(Base + Lift + Out * Outer);
			Coordinates.Add(FVector2D(Edge.Place, 0.0));
			Coordinates.Add(FVector2D(Edge.Place, 1.0));
			if (Index == 0 || bBuilt) { continue; }
			const int32 Last = Index * 2;
			Triangles.Append({ Last - 2, Last - 1, Last, Last, Last - 1, Last + 1 });
		}
		TArray<FVector> Normals;
		Normals.Init(FVector::UpVector, Vertices.Num());
		TArray<FColor> Colors;
		Colors.Init(Tint, Vertices.Num());
		if (bBuilt) { Mesh->UpdateMeshSection(0, Vertices, Normals, Coordinates, Colors, {}); return; }
		Mesh->CreateMeshSection(0, Vertices, Triangles, Normals, Coordinates, Colors, {}, false);
		Mesh->SetMaterial(0, Material);
	}
}

ASlashManager::ASlashManager()
{
	PrimaryActorTick.bCanEverTick = true;
	Trail = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Lysbue"));
	SetRootComponent(Trail);
	Trail->SetMobility(EComponentMobility::Movable);
	Trail->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Trail->SetGenerateOverlapEvents(false);
	Trail->SetCanEverAffectNavigation(false);
	Trail->SetCastShadow(false);
	Trail->bReceivesDecals = false;
	for (int32 Index = 0; Index < MaxWaves; ++Index)
	{
		UProceduralMeshComponent* Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(*FString::Printf(TEXT("Boelge%d"), Index));
		Mesh->SetupAttachment(Trail);
		Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
		Mesh->bReceivesDecals = false;
		WaveMeshes.Add(Mesh);
	}
	Petals = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Blader"));
	Petals->SetupAttachment(Trail);
	Petals->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Petals->SetGenerateOverlapEvents(false);
	Petals->SetCanEverAffectNavigation(false);
	Petals->SetCastShadow(false);
	Petals->bReceivesDecals = false;
}

void ASlashManager::BeginPlay()
{
	Super::BeginPlay();
	Sim.Reset();
	for (FWaveSim& Wave : Waves) { Wave.Reset(); }
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materialer/M_Bue")))
	{
		Paint = UMaterialInstanceDynamic::Create(Material, this);
		for (int32 Index = 0; Index < MaxWaves; ++Index) { WavePaints.Add(UMaterialInstanceDynamic::Create(Material, this)); }
	}
	Trail->SetVisibility(false);
	for (UProceduralMeshComponent* Mesh : WaveMeshes) { Mesh->SetVisibility(false); }
	if (UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))) { Petals->SetStaticMesh(Ball); }
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath)) { Petals->SetMaterial(0, Material); }
	TArray<FTransform> Start;
	Start.Init(SlashLook::Hidden, SlashLook::PetalCount);
	Petals->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Petals->AddInstances(Start, false, false, false);
	static const FLinearColor Colors[] = { FLinearColor(FColor(0xFF, 0x9A, 0xC8)), FLinearColor::White, FLinearColor(FColor(0xB6, 0xF2, 0x4E)), FLinearColor(FColor(0xFF, 0xD8, 0x5A)) };
	for (int32 Index = 0; Index < SlashLook::PetalCount; ++Index)
	{
		const FLinearColor& Tint = Colors[Index % UE_ARRAY_COUNT(Colors)];
		Petals->SetCustomData(Index, { Tint.R, Tint.G, Tint.B, 0.f, 1.2f }, false);
	}
}

void ASlashManager::ResetForRun()
{
	Sim.Reset();
	for (FWaveSim& Wave : Waves) { Wave.Reset(); }
	bWaveNext = false;
	Draw(nullptr);
	DrawWaves(nullptr);
}

bool ASlashManager::GetSettings(const AIldriPawn& Ildri, FSlashSettings& Out) const
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const int32 Level = GameMode && GameMode->GetAbilities() ? GameMode->GetAbilities()->GetBasicLevel() : 1;
	if (UHordeSelection::HasAbility(this, TEXT("RadiantArc")))
	{
		Out = SlashNumbers::GetArc(Ildri.GetElement());
		TalentEffects::ApplyArc(Out, Level);
	}
	else if (UHordeSelection::HasAbility(this, SlashLook::Reap))
	{
		Out = SlashNumbers::GetReap();
		TalentEffects::ApplyReap(Out, Level);
	}
	else if (UHordeSelection::HasAbility(this, TEXT("FlareKick"))) { Out = SlashNumbers::GetKick(); }
	else { return false; }
	if (GameMode) { Out = SlashNumbers::WithFactors(Out, GameMode->GetFactors()); }
	return true;
}

void ASlashManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Ildri || !Horde) { return; }
	if (!bLinked)
	{
		bLinked = true;
		AddTickPrerequisiteActor(Ildri);
		AddTickPrerequisiteActor(Horde);
	}

	const FVector Body = Ildri->GetActorLocation();
	FSlashSettings Settings;
	const bool bFighting = Ildri->IsAlive() && !GameMode->IsRunOver() && GetSettings(*Ildri, Settings);
	if (bFighting)
	{
		FVector Target = FVector::ZeroVector;
		FVector TargetVelocity = FVector::ZeroVector;
		const bool bHasTarget = Horde->FindNearest(Body, Settings.Radius * SlashNumbers::TriggerShare, Target, TargetVelocity);
		const FVector Direction = (Target - Body).GetSafeNormal2D();
		const bool bSwing = Sim.TickTrigger(DeltaSeconds, bHasTarget, FVector2f(FVector2D(Direction)), Settings);
		if (bSwing)
		{
			const FWeaponAttack Attack = GameMode->GetUpgrades()->GetWeapon().NextAttack();
			Sim.Strengthen(Attack);
			bWaveNext = Attack.bWave;
			bWaveAround = Attack.bWaveAround;
			WaveDamage = Attack.WaveDamage;
			// Med to elementer veksler sveipene mellom fargene.
			EHordeElement Second = EHordeElement::Fire;
			bSecondColor = !bSecondColor && GameMode->GetUpgrades()->GetSecondElement(Second);
			Color = SlashLook::ColorOf(bSecondColor ? Second : Ildri->GetElement());
			bPetals = UHordeSelection::HasAbility(this, SlashLook::Reap);
			Ildri->NotifySweep(Direction, Sim.GetStep(), Sim.GetRate());
		}
	}
	for (FWaveSim& Wave : Waves)
	{
		if (!Wave.Step(DeltaSeconds) || !bFighting) { continue; }
		Horde->HitInCircle(FVector(FVector2D(Wave.GetCenter()), 0.0), Wave.GetRadius(), Wave.GetDamage(), WaveNumbers::Knockback, EffectFor(Ildri->GetElement()), Wave.GetStruck(),
			[&Wave](const FVector2f& Offset, float EnemyRadius) { return Wave.Reaches(Offset, EnemyRadius); },
			[&](const FHordeHit& Hit) { AMeadowManager::HitGrass(*GameMode, Hit.Location, EffectFor(Ildri->GetElement())); });
	}
	if (Sim.Advance(DeltaSeconds) && bFighting)
	{
		bool bHit = false;
		int32 Kills = 0;
		// Treffet faller paa samme bilde som i animasjonen.
		const FSlashSettings& Swing = Sim.GetSwing();
		const float Crit = GameMode->RollCrit();
		Horde->HitInCircle(Body, Swing.Radius, Swing.Damage * Crit, Swing.Knockback, EffectFor(Ildri->GetElement()), Sim.GetStruck(),
			[this](const FVector2f& Offset, float EnemyRadius) { return Sim.IsInArc(Offset, EnemyRadius); },
			[&](const FHordeHit& Hit) { bHit = true; Kills += Hit.bKilled ? 1 : 0; AMeadowManager::HitGrass(*GameMode, Hit.Location, EffectFor(Ildri->GetElement())); });
		if (bWaveNext)
		{
			Waves[NextWave].Launch(FVector2f(FVector2D(Body)), Sim.GetFacing(), bWaveAround ? UE_TWO_PI : Sim.GetArc(), Swing.Radius, Swing.Damage * WaveNumbers::DamageShare * WaveDamage);
			NextWave = (NextWave + 1) % MaxWaves;
		}
		bWaveNext = false;
		const float Before = Ildri->GetHealth();
		Ildri->Heal(Ildri->GetMaxHealth() * GameMode->GetUpgrades()->GetWeapon().GetSweepHeal(Kills));
		GameMode->GetCounter().AddHealing(0, Ildri->GetHealth() - Before);
		if (bHit) { Ildri->AddCameraKick((Kills > 0 ? SlashLook::KillKick : SlashLook::HitKick) + (Sim.IsHeavy() || Crit > 1.f ? SlashLook::HeavyKick : 0.f)); }
	}
	Draw(Ildri);
	DrawWaves(Ildri);
}

void ASlashManager::DrawPetals(const FVector& Base, bool bShow)
{
	using namespace SlashLook;
	if (!bShow && !bPetalsShown) { return; }
	bPetalsShown = bShow;
	TArray<FTransform> Parts;
	Parts.Init(Hidden, PetalCount);
	const float Fade = Sim.GetFade();
	// Fast tilfeldig plass per blad, saa de ikke hopper mellom bildene.
	FRandomStream Random(71);
	for (int32 Index = 0; Index < PetalCount; ++Index)
	{
		const float Along = Random.FRand();
		const float Share = FMath::Lerp(0.5f, 1.12f, FMath::Sqrt(Random.FRand()));
		const float Rise = Random.FRandRange(-15.f, 60.f);
		const float Spin = Random.FRandRange(0.f, UE_TWO_PI);
		const float Size = Random.FRandRange(0.7f, 1.3f);
		if (!bShow || Along > Sim.GetProgress()) { continue; }
		// Bladene blaaser utover etter at haanden har passert.
		const float Since = Sim.GetProgress() - Along + (1.f - Fade);
		const FVector Out = FQuat(FVector::UpVector, Sim.GetAngle(Along)).GetForwardVector();
		const FVector Place = Base + Out * (Sim.GetSwing().Radius * Share + 45.f * Since) + FVector(0.0, 0.0, Rise + 25.f * Since);
		Parts[Index] = FTransform(FQuat(FVector::UpVector, Spin + Since * 3.f) * FQuat(FVector::ForwardVector, 0.5f), Place, FVector(34.0, 18.0, 6.0) * Size * FMath::Sqrt(Fade) / 100.0);
	}
	Petals->BatchUpdateInstancesTransforms(0, Parts, true, true, true);
}

void ASlashManager::Draw(const AIldriPawn* Ildri)
{
	using namespace SlashLook;
	const bool bShow = Ildri && Paint && Sim.IsVisible();
	Trail->SetVisibility(bShow);
	if (!bShow) { DrawPetals(FVector::ZeroVector, false); return; }
	Paint->SetScalarParameterValue(TEXT("Hode"), Sim.GetProgress());
	Paint->SetScalarParameterValue(TEXT("Styrke"), Sim.GetFade());

	const FVector Base(FVector2D(Ildri->GetActorLocation()), Ildri->GetSweepHeight());
	const double Radius = Sim.GetSwing().Radius;
	DrawPetals(Base, bPetals);
	// En hel ring paa skraa ville hatt et hopp der den moeter seg selv.
	const bool bTilt = Sim.IsHeavy() && Sim.GetSwing().Arc < 359.f;
	DrawArc(Trail, Paint, Base, Radius * InnerShare, Radius, Color, [this, bTilt](float Along)
	{
		return FArcEdge{ Sim.GetAngle(Along), bTilt ? HeavyTilt * (1.f - 2.f * Along) : 0.f, Along };
	});
}

void ASlashManager::DrawWaves(const AIldriPawn* Ildri)
{
	using namespace SlashLook;
	for (int32 Index = 0; Index < MaxWaves; ++Index)
	{
		const FWaveSim& Wave = Waves[Index];
		const bool bShow = Ildri && WavePaints.IsValidIndex(Index) && Wave.IsActive();
		WaveMeshes[Index]->SetVisibility(bShow);
		if (!bShow) { continue; }
		WavePaints[Index]->SetScalarParameterValue(TEXT("Hode"), 1.f);
		WavePaints[Index]->SetScalarParameterValue(TEXT("Styrke"), Wave.GetFade());
		const FVector Base(FVector2D(Wave.GetCenter()), Ildri->GetSweepHeight());
		const bool bAround = Wave.GetArc() >= UE_TWO_PI - UE_KINDA_SMALL_NUMBER;
		DrawArc(WaveMeshes[Index], WavePaints[Index], Base, Wave.GetRadius() - WaveThickness, Wave.GetRadius(), Color, [&Wave, bAround](float Along)
		{
			// M_Bue er bredest rundt 0,7. En bue brukes speilet, saa boelgen er spiss i begge ender. En hel ring er like bred overalt.
			return FArcEdge{ Wave.GetFacing() + Wave.GetArc() * (Along - 0.5f), 0.f, bAround ? 0.7f : 0.7f * (1.f - FMath::Abs(2.f * Along - 1.f)) };
		});
	}
}
