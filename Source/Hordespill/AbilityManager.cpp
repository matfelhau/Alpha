#include "AbilityManager.h"

#include "BossManager.h"
#include "Camera/PlayerCameraManager.h"
#include "ChordManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "Evner/BlazeManager.h"
#include "Evner/GardenManager.h"
#include "Evner/InkManager.h"
#include "Evner/NightManager.h"
#include "Evner/PetalManager.h"
#include "Evner/RainManager.h"
#include "Evner/TeamSim.h"
#include "GameFramework/PlayerController.h"
#include "GameText.h"
#include "HordeGameMode.h"
#include "HordeHUD.h"
#include "HordeManager.h"
#include "HordeRoster.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "Meny/InnstillingLagring.h"
#include "Meadow/MeadowManager.h"
#include "Materials/MaterialInterface.h"
#include "Meny/RundeVisning.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"
#include "Talents/RunTalents.h"
#include "Talents/TalentEffects.h"
#include "Upgrades/SpecialCards.h"
#include "Upgrades/UpgradeSim.h"

namespace AbilityLook
{
	const FName TrailName(TEXT("Trail"));
	const FName BurstName(TEXT("Burst"));
	const FName DropName(TEXT("Drop"));
	const FName EncoreName(TEXT("Encore"));
	const FName OvergrowthName(TEXT("Overgrowth"));
	const FName HarvestName(TEXT("Harvest"));
	const FName DashName(TEXT("WildfireDash"));
	const FName FlashpointName(TEXT("Flashpoint"));
	const FName SafeGardenName(TEXT("SafeGarden"));
	const FName GoldenHourName(TEXT("GoldenHour"));
	const FName DrizzleName(TEXT("Drizzle"));
	const FName StillwaterName(TEXT("Stillwater"));
	const FName FirstFrostName(TEXT("FirstFrost"));
	const FName NightfallName(TEXT("Nightfall"));
	const FName BorrowedTimeName(TEXT("BorrowedTime"));
	const FName MidnightName(TEXT("Midnight"));
	const FName SecondDraftName(TEXT("SecondDraft"));
	const FName FinalPageName(TEXT("FinalPage"));
	/** Automatiske kjoeringer venter til hagen er stor nok til aa synes. */
	constexpr int32 AutoHarvest = 40;
	constexpr int32 AutoFlashpoint = 12;
	constexpr int32 AutoFrost = 12;
	constexpr int32 AutoPage = 12;

	constexpr float PressMemory = 0.15f;
	constexpr float BurstTime = 0.42f;
	constexpr int32 BurstParts = 44;
	constexpr int32 MaxBursts = 4;
	constexpr int32 MaxParts = 1200;

	void GetColors(EHordeEffect Effect, FLinearColor& Outer, FLinearColor& Inner)
	{
		switch (Effect)
		{
		case EHordeEffect::Resonance:
			Outer = FLinearColor(ElementLook::Pink);
			Inner = FLinearColor(ElementLook::Lemon);
			break;
		case EHordeEffect::Rooted:
			Outer = FLinearColor(ElementLook::Leaf);
			Inner = FLinearColor(ElementLook::Coral);
			break;
		case EHordeEffect::Soaked:
			Outer = FLinearColor(ElementLook::Water);
			Inner = FLinearColor(ElementLook::Foam);
			break;
		case EHordeEffect::Echo:
			Outer = FLinearColor(ElementLook::Violet);
			Inner = FLinearColor(ElementLook::PaleGold);
			break;
		case EHordeEffect::Crushed:
			Outer = FLinearColor(ElementLook::Void);
			Inner = FLinearColor(ElementLook::Rim);
			break;
		case EHordeEffect::Magnetized:
			Outer = FLinearColor(ElementLook::Spark);
			Inner = FLinearColor(ElementLook::Steel);
			break;
		case EHordeEffect::Inked:
			Outer = FLinearColor(ElementLook::Ink);
			Inner = FLinearColor(ElementLook::Crimson);
			break;
		default:
			Outer = FMath::Lerp(FLinearColor(Hordespill::Red), FLinearColor(Hordespill::Orange), 0.6f);
			Inner = FLinearColor(Hordespill::Yellow);
			break;
		}
	}

	float GetBurstTime(EHordeEffect Effect) { return EffektForm::HasBurst(Effect) ? EffektForm::BurstTime : BurstTime; }

	UProceduralMeshComponent* MakeForm(AActor& Owner, const FName& Name)
	{
		UProceduralMeshComponent* Mesh = Owner.CreateDefaultSubobject<UProceduralMeshComponent>(Name);
		Mesh->SetupAttachment(Owner.GetRootComponent());
		Mesh->SetMobility(EComponentMobility::Movable);
		// Punktene staar i verden.
		Mesh->SetUsingAbsoluteLocation(true);
		Mesh->SetUsingAbsoluteRotation(true);
		Mesh->SetUsingAbsoluteScale(true);
		Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
		Mesh->SetRenderCustomDepth(true);
		Mesh->bReceivesDecals = false;
		Mesh->SetVisibility(false);
		return Mesh;
	}
}

AAbilityManager::AAbilityManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	BallMesh = FInstancePool::Make(*this, TEXT("EvneKuler"));
	ConeMesh = FInstancePool::Make(*this, TEXT("EvneKjegler"));
	TrailMesh = AbilityLook::MakeForm(*this, TEXT("SporForm"));
	for (int32 Index = 0; Index < AbilityLook::MaxBursts; ++Index) { BurstMeshes.Add(AbilityLook::MakeForm(*this, *FString::Printf(TEXT("PulsForm%d"), Index))); }
}

void AAbilityManager::BeginPlay()
{
	Super::BeginPlay();
	Balls.SetUp(BallMesh, TEXT("/Engine/BasicShapes/Sphere.Sphere"), AbilityLook::MaxParts);
	Cones.SetUp(ConeMesh, TEXT("/Engine/BasicShapes/Cone.Cone"), AbilityLook::MaxParts);
	FormMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materialer/M_ToonVertex.M_ToonVertex"));
}

void AAbilityManager::ResetForRun()
{
	Moments.Reset();
	Repeats.Reset();
	TwiceUses = FUseCounter();
	SoonerUses = FUseCounter();
	Trail.Reset();
	Bursts.Reset();
	Repeat.Reset();
	for (float& Time : Pressed) { Time = 0.f; }
	// Figuren kan vaere byttet, og velges foerst naar runden er i gang.
	bSlotsReady = false;
}

void AAbilityManager::SetUpTalents()
{
	const UHordeSelection* Selection = UHordeSelection::Get(this);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (!Selection || !GameMode) { return; }
	auto LevelOf = [this](FName Ability) { return RunTalents::GetLevel(this, Ability); };
	const TArray<FName>& Abilities = Selection->GetSelected().Abilities;
	BasicLevel = Abilities.Num() > 0 ? LevelOf(Abilities[0]) : 1;

	// Fra grunntallene hver gang, saa ingenting blir med fra forrige runde.
	FTrailSettings Laying;
	TalentEffects::ApplyTrail(Laying, LevelOf(AbilityLook::TrailName));
	Trail.SetSettings(Laying);
	Burst = FBurstSettings();
	TalentEffects::ApplyBurst(Burst, LevelOf(AbilityLook::BurstName));
	if (AChordManager* Chords = GameMode->GetChords())
	{
		FChordSettings Rings;
		FDropSettings Beats;
		TalentEffects::ApplyChord(Rings, LevelOf(TEXT("PowerChord")));
		TalentEffects::ApplyEncore(Rings, LevelOf(AbilityLook::EncoreName));
		TalentEffects::ApplyDrop(Beats, LevelOf(AbilityLook::DropName));
		Chords->SetSettings(Rings, Beats);
	}
	FOvergrowthSettings Vines;
	TalentEffects::ApplyOvergrowth(Vines, LevelOf(AbilityLook::OvergrowthName));
	if (AGardenManager* Garden = GameMode->GetGarden())
	{
		FHarvestSettings Harvesting;
		TalentEffects::ApplyHarvest(Harvesting, LevelOf(AbilityLook::HarvestName));
		Garden->SetSettings(Vines, Harvesting);
	}
	if (AHordeManager* Horde = GameMode->GetHorde()) { Horde->GetSim().SetRootedDamage(Vines.RootedDamage); }
}

void AAbilityManager::SetUpSlots()
{
	bSlotsReady = true;
	// Foerst, for ventetidene leses under.
	SetUpTalents();
	const UHordeSelection* Selection = UHordeSelection::Get(this);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AChordManager* Chords = GameMode ? GameMode->GetChords() : nullptr;
	const AGardenManager* Garden = GameMode ? GameMode->GetGarden() : nullptr;
	const ABlazeManager* Blaze = GameMode ? GameMode->GetBlaze() : nullptr;
	const APetalManager* Petals = GameMode ? GameMode->GetPetals() : nullptr;
	const ARainManager* Rain = GameMode ? GameMode->GetRain() : nullptr;
	const ANightManager* Night = GameMode ? GameMode->GetNight() : nullptr;
	const AInkManager* Ink = GameMode ? GameMode->GetInk() : nullptr;
	for (int32 Index = 0; Index < NumSlots; ++Index)
	{
		FSlot& Slot = Slots[Index];
		Slot = FSlot();
		if (!Selection) { continue; }
		const TArray<FName>& Abilities = Selection->GetSelected().Abilities;
		const FName Ability = Abilities.IsValidIndex(Index + 1) ? Abilities[Index + 1] : FName();
		// Evner som ikke er bygget ennaa, vises ikke.
		if (Ability == AbilityLook::TrailName) { Slot.Cooldown.Length = Trail.GetSettings().Cooldown; }
		else if (Ability == AbilityLook::BurstName) { Slot.Cooldown.Length = Burst.Cooldown; }
		else if (Ability == AbilityLook::DropName && Chords) { Slot.Cooldown.Length = 0.f; }
		else if (Ability == AbilityLook::EncoreName && Chords)
		{
			Slot.Cooldown.Length = Chords->GetSettings().EncoreCooldown;
			Slot.Cooldown.Uses = Chords->GetSettings().EncoreUses;
		}
		else if (Ability == AbilityLook::OvergrowthName && Garden) { Slot.Cooldown.Length = Garden->GetOvergrowth().Cooldown; }
		else if (Ability == AbilityLook::HarvestName && Garden) { Slot.Cooldown.Length = Garden->GetHarvest().Cooldown; }
		else if (Ability == AbilityLook::DashName && Blaze) { Slot.Cooldown.Length = Blaze->GetDash().Cooldown; }
		else if (Ability == AbilityLook::FlashpointName && Blaze) { Slot.Cooldown.Length = Blaze->GetFlashpoint().Cooldown; }
		else if (Ability == AbilityLook::SafeGardenName && Petals) { Slot.Cooldown.Length = Petals->GetGarden().Cooldown; }
		else if (Ability == AbilityLook::GoldenHourName && Petals) { Slot.Cooldown.Length = Petals->GetStorm().Cooldown; }
		else if (Ability == AbilityLook::StillwaterName && Rain) { Slot.Cooldown.Length = Rain->GetStillwater().Cooldown; }
		else if (Ability == AbilityLook::FirstFrostName && Rain) { Slot.Cooldown.Length = Rain->GetFrost().Cooldown; }
		else if (Ability == AbilityLook::BorrowedTimeName && Night) { Slot.Cooldown.Length = Night->GetSettings().Cooldown; }
		else if (Ability == AbilityLook::MidnightName && Night) { Slot.Cooldown.Length = Night->GetSettings().MidnightCooldown; }
		else if (Ability == AbilityLook::SecondDraftName && Ink) { Slot.Cooldown.Length = Ink->GetDraft().Cooldown; }
		else if (Ability == AbilityLook::FinalPageName && Ink) { Slot.Cooldown.Length = Ink->GetPage().Cooldown; }
		else { continue; }
		Slot.Ability = Ability;
	}
}

void AAbilityManager::Press(int32 Slot)
{
	if (Slot >= 0 && Slot < NumSlots) { Pressed[Slot] = AbilityLook::PressMemory; }
}

void AAbilityManager::Tick(float DeltaSeconds)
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
	if (!bSlotsReady) { SetUpSlots(); }
	Clock = FMath::Fmod(Clock + DeltaSeconds, 1000.f);
	// I ekte tid, for spillet staar nesten stille bak naerbildet.
	Moments.Step(static_cast<float>(FMath::Min(FApp::GetDeltaTime(), 0.1)));

	const FUpgradeFactors& Factors = GameMode->GetFactors();
	TrailScale = Factors.Area;
	const bool bFighting = Ildri->IsAlive() && !GameMode->IsRunOver();
	if (!bFighting)
	{
		Trail.End();
		Repeat.Reset();
	}
	if (Repeat.IsSet())
	{
		Repeat->Left -= DeltaSeconds;
		if (Repeat->Left <= 0.f)
		{
			const FBurstRepeat Again = Repeat.GetValue();
			Repeat.Reset();
			UseBurst(Again.Position, Again.Effect, *Ildri, *Horde, Factors, Again.Source, Again.Crit, true);
		}
	}
	Trail.Follow(DeltaSeconds, [this, Horde](const FVector2f& From, FVector2f& OutEnemy)
	{
		FVector Place = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		if (!Horde->FindNearest(FVector(FVector2D(From), 0.0), Trail.GetSettings().FollowSight, Place, Velocity)) { return false; }
		OutEnemy = FVector2f(FVector2D(Place));
		return true;
	});
	Trail.Step(DeltaSeconds, FVector2f(FVector2D(Ildri->GetActorLocation())), [&](const FVector2f& Start, const FVector2f& End)
	{
		if (!bFighting) { return; }
		const FTrailSettings& Settings = Trail.GetSettings();
		Horde->HitTrail(Start, End, Settings.Radius * Factors.Area, Settings.Damage * Factors.Damage, Settings.Interval, TrailEffect);
		if (AMeadowManager* Meadow = GameMode->GetMeadow()) { Meadow->Strike(End, Settings.Radius * Factors.Area, TrailEffect, AMeadowManager::AbilityHeat); }
	});

	for (int32 Index = 0; Index < NumSlots; ++Index)
	{
		FSlot& Slot = Slots[Index];
		if (!Slot.IsUsed()) { continue; }
		// Tempo gjoer ventetiden kortere.
		if (bFighting) { Slot.Cooldown.Step(DeltaSeconds * Factors.AttackSpeed); }
		if (Slot.Ability == AbilityLook::DropName)
		{
			// Tidspunktet for trykket er hele evnen, saa det huskes aldri til senere.
			const bool bPress = Ildri->IsAutopilot() ? GameMode->GetBeat().GetPassed() > 0 : Pressed[Index] > 0.f;
			if (bFighting && bPress) { UseSlot(Index, *Ildri, *Horde, Factors); }
			Pressed[Index] = 0.f;
			continue;
		}
		if (bFighting && (Pressed[Index] > 0.f || Ildri->IsAutopilot()) && CanUse(Slot.Ability, Ildri->IsAutopilot()) && Slot.Cooldown.TryUse())
		{
			Pressed[Index] = 0.f;
			UseSlot(Index, *Ildri, *Horde, Factors, GameMode->RollCrit());
		}
		Pressed[Index] = FMath::Max(0.f, Pressed[Index] - DeltaSeconds);
	}

	StepRepeats(DeltaSeconds, bFighting, *Ildri, *Horde, Factors);

	ShowSlots(Factors.AttackSpeed);

	Balls.Begin();
	Cones.Begin();
	DrawTrail();
	DrawBursts();
	DrawForms();
	Balls.Flush();
	Cones.Flush();
	for (int32 Index = Bursts.Num() - 1; Index >= 0; --Index)
	{
		Bursts[Index].Age += DeltaSeconds;
		if (Bursts[Index].Age >= AbilityLook::GetBurstTime(Bursts[Index].Effect)) { Bursts.RemoveAt(Index, EAllowShrinking::No); }
	}
}

bool AAbilityManager::CanUse(FName Ability, bool bAuto) const
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (Ability == AbilityLook::EncoreName) { return GameMode->GetChords()->CanEncore(); }
	if (Ability == AbilityLook::StillwaterName) { return GameMode->GetRain()->HasRing(); }
	if (Ability == AbilityLook::FirstFrostName) { return GameMode->GetRain()->HasSoaked(bAuto ? AbilityLook::AutoFrost : 1); }
	if (Ability == AbilityLook::FinalPageName) { return GameMode->GetInk()->HasInked(bAuto ? AbilityLook::AutoPage : 1); }
	if (Ability == AbilityLook::MidnightName) { return GameMode->GetNight()->GetSaved() > 0.f && !(bAuto && GameMode->GetNight()->IsSaving()); }
	if (Ability == AbilityLook::FlashpointName) { return GameMode->GetBlaze()->HasBurning(bAuto ? AbilityLook::AutoFlashpoint : 1); }
	if (Ability == AbilityLook::HarvestName || Ability == AbilityLook::GoldenHourName) { return GameMode->GetGarden()->GetFlowerCount() >= (bAuto ? AbilityLook::AutoHarvest : 1); }
	// Automatiske kjoeringer bruker resten saa snart det er klart.
	return true;
}

void AAbilityManager::UseSlot(int32 Slot, AIldriPawn& Ildri, AHordeManager& Horde, const FUpgradeFactors& Factors, float Crit)
{
	Use(Slots[Slot].Ability, Ildri, Horde, Factors, Crit);
	ApplyCards(Slots[Slot], Ildri, Factors, Crit);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const ABossManager* Bosses = Horde.GetBosses();
	// Ankomsten til en boss fyller skjermen selv, og fartsmaalinger skal gaa i jevn fart.
	const bool bCanFreeze = !GameMode->IsBenchmark() && !(Bosses && Bosses->GetMoments().IsArriving());
	Moments.Use(Slots[Slot].Ability, Slot == NumSlots - 1, bCanFreeze);
}

void AAbilityManager::ApplyCards(FSlot& Slot, const AIldriPawn& Ildri, const FUpgradeFactors& Factors, float Crit)
{
	if (Slot.Ability == Factors.TwiceAbility && TwiceUses.Count(SpecialRules::TwiceEvery))
	{
		Repeats.Add({ Slot.Ability, FVector2f(FVector2D(Ildri.GetActorLocation())), Ildri.GetElement(), EHordeDamage::Burst, false, Crit }, SpecialRules::TwiceDelay);
	}
	if (Slot.Ability == Factors.SoonerAbility && SoonerUses.Count(SpecialRules::TwiceEvery)) { Slot.Cooldown.Shorten(Factors.SoonerWait); }
}

void AAbilityManager::RepeatAssist(FName Ability, const FVector2f& Position, EHordeElement Element, EHordeDamage Source)
{
	Repeats.Add({ Ability, Position, Element, Source, true }, SpecialRules::TwiceDelay);
}

void AAbilityManager::StepRepeats(float DeltaSeconds, bool bFighting, AIldriPawn& Ildri, AHordeManager& Horde, const FUpgradeFactors& Factors)
{
	if (!bFighting) { Repeats.Reset(); return; }
	Repeats.Step(DeltaSeconds, [&](const FRepeat& Next)
	{
		if (Next.bAssist) { UseAssist(Next.Ability, Next.Position, Next.Element, Next.Source); return; }
		if (Next.Ability == AbilityLook::BurstName)
		{
			FUpgradeFactors Weaker = Factors;
			Weaker.Damage *= SpecialRules::TwiceDamage;
			UseBurst(Next.Position, EffectFor(Next.Element), Ildri, Horde, Weaker, Next.Source, Next.Crit, true);
		}
		// Ringene er alt spilt om igjen, saa her kommer en til.
		else if (Next.Ability == AbilityLook::EncoreName) { AHordeGameMode::Get(this)->GetChords()->PlayAssist(Next.Position, 1, Factors.Area, Next.Source, SpecialRules::TwiceDamage); }
	});
}

void AAbilityManager::Use(FName Ability, AIldriPawn& Ildri, AHordeManager& Horde, const FUpgradeFactors& Factors, float Crit)
{
	const FVector2f Position(FVector2D(Ildri.GetActorLocation()));
	const EHordeEffect Effect = EffectFor(Ildri.GetElement());
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (Ability == AbilityLook::TrailName)
	{
		TrailEffect = Effect;
		Trail.Begin(Position);
	}
	else if (Ability == AbilityLook::BurstName)
	{
		UseBurst(Position, Effect, Ildri, Horde, Factors, EHordeDamage::Burst, Crit);
	}
	else if (Ability == AbilityLook::DropName) { GameMode->GetChords()->PressDrop(); }
	else if (Ability == AbilityLook::EncoreName) { GameMode->GetChords()->PlayEncore(); }
	else if (Ability == AbilityLook::OvergrowthName) { GameMode->GetGarden()->Overgrow(Position); }
	else if (Ability == AbilityLook::HarvestName) { GameMode->GetGarden()->Harvest(Position); }
	else if (Ability == AbilityLook::DashName) { GameMode->GetBlaze()->Dash(); }
	else if (Ability == AbilityLook::FlashpointName) { GameMode->GetBlaze()->Ignite(Position); }
	else if (Ability == AbilityLook::SafeGardenName) { GameMode->GetPetals()->GrowGarden(Position); }
	else if (Ability == AbilityLook::GoldenHourName) { GameMode->GetPetals()->RaiseStorm(Position); }
	else if (Ability == AbilityLook::StillwaterName) { GameMode->GetRain()->CloseRing(); }
	else if (Ability == AbilityLook::FirstFrostName) { GameMode->GetRain()->Freeze(Position); }
	else if (Ability == AbilityLook::BorrowedTimeName) { GameMode->GetNight()->BeginSaving(); }
	else if (Ability == AbilityLook::MidnightName) { GameMode->GetNight()->Strike(); }
	else if (Ability == AbilityLook::SecondDraftName) { GameMode->GetInk()->PlaceDouble(Position); }
	else if (Ability == AbilityLook::FinalPageName) { GameMode->GetInk()->TurnPage(Position); }
}

void AAbilityManager::UseBurst(const FVector2f& Position, EHordeEffect Effect, AIldriPawn& Ildri, AHordeManager& Horde, const FUpgradeFactors& Factors, EHordeDamage Source, float Crit, bool bAgain)
{
	if (!bAgain && Burst.RepeatDelay > 0.f) { Repeat = FBurstRepeat{ Position, Effect, Source, Burst.RepeatDelay, Crit }; }
	const int32 Hits = Horde.HitBurst(Position, Burst.Radius * Factors.Area, Burst.Damage * Factors.Damage * Crit, Burst.Bonus * Factors.Damage * Crit, Burst.Knockback, Effect, Source);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (AMeadowManager* Meadow = GameMode ? GameMode->GetMeadow() : nullptr) { Meadow->Strike(Position, Burst.Radius * Factors.Area, Effect, AMeadowManager::AbilityHeat); }
	if (Bursts.Num() >= AbilityLook::MaxBursts) { Bursts.RemoveAt(0, EAllowShrinking::No); }
	Bursts.Add({ Position, Effect, Burst.Radius * Factors.Area, 0.f });
	Ildri.AddCameraKick(Hits > 0 ? 0.45f : 0.2f);
}

void AAbilityManager::UseAssist(FName Ability, const FVector2f& Position, EHordeElement Element, EHordeDamage Source)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Ildri || !Horde) { return; }
	const FUpgradeFactors& Factors = GameMode->GetFactors();
	if (Ability == AbilityLook::BurstName) { UseBurst(Position, EffectFor(Element), *Ildri, *Horde, Factors, Source); }
	else if (Ability == AbilityLook::EncoreName) { GameMode->GetChords()->PlayAssist(Position, TeamRules::HelperRings, Factors.Area, Source); }
	else if (Ability == AbilityLook::OvergrowthName) { GameMode->GetGarden()->Overgrow(Position, Source); }
	else if (Ability == AbilityLook::FlashpointName) { GameMode->GetBlaze()->Ignite(Position, Source); }
	else if (Ability == AbilityLook::SafeGardenName) { GameMode->GetPetals()->GrowGarden(Position, Source); }
	else if (Ability == AbilityLook::DrizzleName) { GameMode->GetRain()->PourHelper(Position, Source); }
	else if (Ability == AbilityLook::NightfallName) { GameMode->GetNight()->SpreadHelper(Position, Source); }
	else if (Ability == AbilityLook::SecondDraftName) { GameMode->GetInk()->PlaceDouble(Position, Source); }
}

void AAbilityManager::ShowSlots(float Speed) const
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	AHordeHUD* Hud = Player ? Player->GetHUD<AHordeHUD>() : nullptr;
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (!Hud || !GameMode) { return; }
	const FMenyTaster& Keys = UInnstillingLagring::GetCurrentKeys();
	const float Pace = FMath::Max(0.01f, Speed);
	TArray<FRundeEvne> Shown;
	for (int32 Index = 0; Index < NumSlots; ++Index)
	{
		const FSlot& Slot = Slots[Index];
		if (!Slot.IsUsed()) { continue; }
		FRundeEvne& Ability = Shown.AddDefaulted_GetRef();
		Ability.Icon = Slot.Ability;
		Ability.Key = Keys.GetName(static_cast<EMenytast>(static_cast<int32>(EMenytast::Ability1) + Index), false);
		Ability.Cooldown = Slot.Cooldown.Length / Pace;
		Ability.Left = Slot.Cooldown.GetWait() / Pace;
		if (Slot.Ability == AbilityLook::DropName)
		{
			const FBeatClock& Beat = GameMode->GetBeat();
			const int32 Chain = GameMode->GetChords()->GetDrop().GetChain();
			if (Chain > 0) { Ability.Badge = GameText::Chain(Chain); }
			Ability.Pulse = 1.f - Beat.GetTimeToNext() / Beat.GetBeatLength();
		}
		else if (Slot.Cooldown.Uses > 1) { Ability.Badge = FString::FromInt(Slot.Cooldown.GetUsesLeft()); }
		else if (Slot.Ability == AbilityLook::HarvestName || Slot.Ability == AbilityLook::GoldenHourName) { Ability.Badge = FString::FromInt(GameMode->GetGarden()->GetFlowerCount()); }
		// Kanten slaar mens ringen kan sluttes.
		else if (Slot.Ability == AbilityLook::StillwaterName && GameMode->GetRain()->HasRing()) { Ability.Pulse = FMath::Frac(GameMode->GetRunTime() * 2.f); }
		else if (Slot.Ability == AbilityLook::MidnightName && GameMode->GetNight()->GetSaved() >= 1.f) { Ability.Badge = GameText::Short(FMath::RoundToInt32(GameMode->GetNight()->GetSaved())); }
	}
	Hud->SetAbilities(Shown);
}

void AAbilityManager::PushGrowth(const FVector& Ground, double Tall, double Seed, EHordeEffect Effect)
{
	using namespace ElementLook;
	if (Tall < 2.0) { return; }
	FLinearColor Outer;
	FLinearColor Inner;
	AbilityLook::GetColors(Effect, Outer, Inner);
	switch (Effect)
	{
	case EHordeEffect::Resonance:
	{
		// Lydstolper som hopper i takt med hverandre.
		const double Beat = 0.45 + 0.55 * FMath::Abs(FMath::Sin(Clock * 7.0 + Seed * 1.7));
		Balls.Push(Ground + FVector(0.0, 0.0, Tall * Beat * 0.5), FVector(15.0, 15.0, Tall * Beat), FQuat::Identity, FMath::Sin(Seed * 5.0) > 0.0 ? Outer : Inner, 1.6f);
		break;
	}
	case EHordeEffect::Rooted:
		Cones.Push(Ground + FVector(0.0, 0.0, Tall * 0.4), FVector(17.0, 17.0, Tall * 0.8), LeanOut(Seed * 2.4, 0.3 + 0.08 * FMath::Sin(Clock * 3.0 + Seed)), Outer, 0.7f);
		Balls.Push(Ground + Around(Seed * 2.4, Tall * 0.24, Tall * 0.78), FVector(26.0), FQuat::Identity, Inner, 1.1f);
		break;
	case EHordeEffect::Soaked:
	{
		// Vannsoeyler som spruter opp og faller, med en draape som slipper toppen.
		const double Jump = FMath::Abs(FMath::Sin(Clock * 5.0 + Seed * 2.3));
		const double High = Tall * (0.35 + 0.65 * Jump);
		Cones.Push(Ground + FVector(0.0, 0.0, High * 0.5), FVector(26.0, 26.0, High), LeanOut(Seed * 2.4, 0.12), Outer, 1.1f);
		Balls.Push(Ground + Around(Seed * 2.4, 9.0, High + 9.0), FVector(17.0, 17.0, 23.0), FQuat::Identity, Inner, 1.3f);
		break;
	}
	case EHordeEffect::Echo:
	{
		// Et timeglass som vipper sakte: to kjegler med spissen mot hverandre, og et lys i midten.
		const double Tip = 0.22 * FMath::Sin(Clock * 2.5 + Seed);
		const FQuat Lean = LeanOut(Seed * 2.4, Tip);
		const FVector Middle = Ground + FVector(0.0, 0.0, Tall * 0.5);
		const FVector Half = Lean.RotateVector(FVector(0.0, 0.0, Tall * 0.23));
		const FVector Size(Tall * 0.44, Tall * 0.44, Tall * 0.46);
		Cones.Push(Middle - Half, Size, Lean, Outer, 1.3f);
		Cones.Push(Middle + Half, Size, Lean * LeanOut(0.0, UE_DOUBLE_PI), Outer, 1.3f);
		Balls.Push(Middle, FVector(Tall * 0.2), FQuat::Identity, Inner, 2.0f);
		break;
	}
	case EHordeEffect::Crushed:
	{
		// Svart kule med en lys skive rundt, som svever og synker.
		const double High = Tall * (0.55 + 0.12 * FMath::Sin(Clock * 4.0 + Seed));
		Balls.Push(Ground + FVector(0.0, 0.0, High), FVector(Tall * 0.55), FQuat::Identity, Outer, 0.f);
		Balls.Push(Ground + FVector(0.0, 0.0, High), FVector(Tall * 0.95, Tall * 0.95, 4.0), LeanOut(Clock * 1.5 + Seed, 0.35), Inner, 1.5f);
		break;
	}
	case EHordeEffect::Magnetized:
	{
		// Staalpigger som reiser seg som jernspon, med en gnist i spissen.
		const double Jolt = 1.0 + 0.1 * FMath::Sin(Clock * 31.0 + Seed * 7.0);
		const double Lean = 0.45 * FMath::Sin(Seed * 5.0);
		Cones.Push(Ground + FVector(0.0, 0.0, Tall * 0.45 * Jolt), FVector(15.0, 15.0, Tall * 0.9 * Jolt), LeanOut(Seed * 2.4, Lean), Inner, 0.5f);
		Balls.Push(Ground + Around(Seed * 2.4, Tall * 0.45 * Lean, Tall * 0.92 * Jolt), FVector(15.0), FQuat::Identity, Outer, 2.2f);
		break;
	}
	case EHordeEffect::Inked:
	{
		// En blekkdraape som reiser seg og siger, med en roed strek rundt foten.
		const double Rise = 1.0 + 0.16 * FMath::Sin(Clock * 6.0 + Seed * 3.0);
		Balls.Push(Ground + FVector(0.0, 0.0, Tall * 0.22), FVector(Tall * 0.5, Tall * 0.5, Tall * 0.44), FQuat::Identity, Outer, 0.f);
		Cones.Push(Ground + FVector(0.0, 0.0, Tall * 0.6 * Rise), FVector(Tall * 0.3, Tall * 0.3, Tall * 0.65 * Rise), LeanOut(Seed * 2.4, 0.2), Outer, 0.f);
		Balls.Push(Ground + FVector(0.0, 0.0, 5.0), FVector(Tall * 0.85, Tall * 0.85, 4.0), FQuat::Identity, Inner, 1.4f);
		break;
	}
	default:
	{
		const double Flicker = 1.0 + 0.3 * FMath::Sin(Clock * 18.0 + Seed * 4.0);
		Cones.Push(Ground + FVector(0.0, 0.0, Tall * Flicker * 0.5), FVector(38.0, 38.0, Tall * Flicker), LeanOut(Clock * 3.0 + Seed, 0.16), Outer, 1.4f);
		Balls.Push(Ground + FVector(-15.0, 0.0, Tall * 0.2), FVector(20.0, 20.0, 28.0), FQuat::Identity, Inner, 2.0f);
		break;
	}
	}
}

void AAbilityManager::DrawTrail()
{
	using namespace ElementLook;
	if (EffektForm::HasTrail(TrailEffect)) { return; }
	const TArray<FTrailPoint>& Points = Trail.GetPoints();
	const FTrailSettings& Settings = Trail.GetSettings();
	FLinearColor Outer;
	FLinearColor Inner;
	AbilityLook::GetColors(TrailEffect, Outer, Inner);
	// Groent forsvinner mot gresset, saa Bloom faar et teppe av lyse kronblader. Sound er ren rosa, saa de to ikke ligner.
	const FLinearColor Carpet = TrailEffect == EHordeEffect::Rooted ? FMath::Lerp(FLinearColor(ElementLook::Coral), FLinearColor(Hordespill::Cream), 0.55f) : FMath::Lerp(Outer, Inner, TrailEffect == EHordeEffect::Resonance ? 0.f : 0.25f);
	for (const FTrailPoint& Point : Points)
	{
		// Vokser fort opp, og synker den siste biten saa man ser hvor det snart er trygt.
		const double Strength = FMath::Min(1.f, Point.Age / 0.12f) * FMath::Clamp((Settings.Life - Point.Age) / 0.6f, 0.f, 1.f);
		const FVector Ground(Point.Position.X, Point.Position.Y, 0.0);
		// Fast tilfeldig tall per sted, saa ingenting hopper naar de eldste punktene fjernes.
		const double Seed = FMath::Frac(Point.Home.X * 0.0137f + Point.Home.Y * 0.0213f) * UE_DOUBLE_TWO_PI;
		const double Width = Settings.Radius * TrailScale * 2.0 * (0.55 + 0.45 * Strength);
		// Flat glo paa bakken viser hvor bredt sporet er.
		Balls.Push(Ground + FVector(0.0, 0.0, 1.0), FVector(Width, Width, 7.0 * Strength), FQuat::Identity, Carpet, 0.5f);
		for (int32 Part = 0; Part < 3; ++Part)
		{
			const double Angle = Seed + UE_DOUBLE_TWO_PI * Part / 3.0;
			PushGrowth(Ground + Around(Angle, Settings.Radius * TrailScale * 0.55, 0.0), (52.0 + 14.0 * FMath::Sin(Seed * 3.0 + Part)) * Strength, Seed + Part * 2.1, TrailEffect);
		}
	}
}

void AAbilityManager::DrawBursts()
{
	using namespace ElementLook;
	for (const FBurstLook& Look : Bursts)
	{
		if (EffektForm::HasBurst(Look.Effect)) { continue; }
		FLinearColor Outer;
		FLinearColor Inner;
		AbilityLook::GetColors(Look.Effect, Outer, Inner);
		const double Time = Look.Age / AbilityLook::BurstTime;
		const double Out = 1.0 - FMath::Cube(1.0 - Time);
		const double Radius = Look.Radius * (0.1 + 0.9 * Out);
		const double Fade = 1.0 - Time * Time;
		const double Length = UE_DOUBLE_TWO_PI * Radius / AbilityLook::BurstParts * 1.5;
		const FVector Center(Look.Center.X, Look.Center.Y, 0.0);
		for (int32 Part = 0; Part < AbilityLook::BurstParts; ++Part)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Part / AbilityLook::BurstParts;
			// Ringen er like stor som rekkevidden naar den stopper.
			Balls.Push(Center + Around(Angle, Radius, 30.0), FVector(46.0 * Fade, Length, 46.0 * Fade), FQuat(FVector::UpVector, Angle), Outer, 1.6f);
			if (Part % 2 == 0) { PushGrowth(Center + Around(Angle, Radius * 0.86, 10.0), 120.0 * Fade, Part, Look.Effect); }
			if (Part % 4 == 0) { PushGrowth(Center + Around(Angle + 0.2, Radius * 0.5, 0.0), 80.0 * Fade, Part + 0.5, Look.Effect); }
		}
	}
}

void AAbilityManager::ShowForm(UProceduralMeshComponent* Mesh)
{
	const FEffektMesh& Form = Mesh == TrailMesh ? TrailForm : BurstForm;
	const bool bShow = !Form.IsEmpty();
	Mesh->SetVisibility(bShow);
	if (!bShow) { return; }
	// Antallet punkter er alltid det samme, saa bare plassene og fargene flyttes over.
	if (Mesh->GetNumSections() > 0)
	{
		Mesh->UpdateMeshSection(0, Form.GetPlaces(), {}, {}, Form.GetColors(), {});
		return;
	}
	TArray<int32> Triangles;
	FEffektMesh::FillTriangles(Form.GetMaxRows(), Triangles);
	TArray<FVector> Normals;
	Normals.Init(FVector::UpVector, Form.GetPlaces().Num());
	Mesh->CreateMeshSection(0, Form.GetPlaces(), Triangles, Normals, {}, Form.GetColors(), {}, false);
	Mesh->SetMaterial(0, FormMaterial);
}

void AAbilityManager::DrawForms()
{
	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	const FVector Eye = Controller && Controller->PlayerCameraManager ? Controller->PlayerCameraManager->GetCameraLocation() : FVector(-1500.0, 0.0, 1500.0);
	TrailForm.Begin(Eye);
	EffektForm::DrawTrail(TrailForm, TrailEffect, Trail.GetPoints(), Trail.GetEmbers(), Trail.GetSettings().Life, TrailScale, Clock);
	if (TrailForm.HasShapes() || TrailMesh->IsVisible())
	{
		TrailForm.End();
		ShowForm(TrailMesh);
	}
	for (int32 Index = 0; Index < BurstMeshes.Num(); ++Index)
	{
		const bool bUsed = Bursts.IsValidIndex(Index) && EffektForm::HasBurst(Bursts[Index].Effect);
		if (!bUsed && !BurstMeshes[Index]->IsVisible()) { continue; }
		BurstForm.Begin(Eye);
		if (bUsed) { EffektForm::DrawBurst(BurstForm, Bursts[Index].Effect, Bursts[Index].Center, Bursts[Index].Radius, Bursts[Index].Age, Clock); }
		BurstForm.End();
		ShowForm(BurstMeshes[Index]);
	}
}
