#include "HordeLyd.h"

#include "../AbilityManager.h"
#include "../BossManager.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../IldriPawn.h"
#include "../Meadow/MeadowManager.h"
#include "../Meny/InnstillingLagring.h"
#include "../Meny/MenyActor.h"
#include "../PickupManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY_STATIC(LogLyd, Log, All);

namespace
{
	int32 FindFusion(const TArray<FMenyKort>& Cards)
	{
		static const FName Fusion(TEXT("Fusion"));
		return Cards.IndexOfByPredicate([](const FMenyKort& Card) { return Card.Icon == Fusion; });
	}
}

FString UHordeLyd::GetAssetPath(ELyd Sound, int32 Variant)
{
	return TEXT("/Game/Lyd/") + FLydRegler::GetFileName(Sound, Variant);
}

float UHordeLyd::GetGroupVolume(ELydgruppe Group)
{
	const UInnstillingLagring* Storage = UInnstillingLagring::Get();
	if (!Storage) { return 1.f; }
	return Group == ELydgruppe::Music ? Storage->GetMusicVolume() : Storage->GetEffectsVolume();
}

bool UHordeLyd::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UHordeLyd::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UHordeLyd, STATGROUP_Tickables);
}

void UHordeLyd::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	// Bilder og maalinger kjoeres mens noen spiller eller jobber paa maskinen.
	const bool bPlayed = AMenyActor::IsWanted() && !AMenyActor::IsPhotographing();
	if (!bPlayed && !FParse::Param(FCommandLine::Get(), TEXT("HordeLyd"))) { return; }
	if (!World.GetAuthGameMode<AHordeGameMode>()) { return; }

	int32 Missing = 0;
	for (int32 Index = 0; Index < static_cast<int32>(ELyd::Count); ++Index)
	{
		const ELyd Sound = static_cast<ELyd>(Index);
		FirstVariant[Index] = Sounds.Num();
		for (int32 Variant = 0; Variant < FLydRegler::GetRule(Sound).Variants; ++Variant)
		{
			const FString Path = GetAssetPath(Sound, Variant);
			USoundBase* Asset = FPackageName::DoesPackageExist(Path) ? LoadObject<USoundBase>(nullptr, *Path) : nullptr;
			Missing += Asset ? 0 : 1;
			Sounds.Add(Asset);
		}
	}
	if (Missing > 0) { UE_LOG(LogLyd, Warning, TEXT("LYD mangler %d av %d filer i Content/Lyd"), Missing, Sounds.Num()); }
	bActive = Missing < Sounds.Num();
	if (UHordeSelection* Selection = UHordeSelection::Get(this))
	{
		Selection->OnSelectionChanged.AddWeakLambda(this, [this](const FHordeCharacter&) { ++Choices; });
		Selection->OnWeaponChanged.AddWeakLambda(this, [this](FName, FName) { ++Choices; });
		Selection->OnElementChanged.AddWeakLambda(this, [this](FName, EHordeElement) { ++Choices; });
	}
}

void UHordeLyd::Play(ELyd Sound, int32 Events)
{
	const UWorld* World = GetWorld();
	if (!bActive || !World) { return; }
	const FLydRegel& Rule = FLydRegler::GetRule(Sound);
	const float GroupVolume = GetGroupVolume(Rule.Group);
	USoundBase* First = Sounds[FirstVariant[static_cast<int32>(Sound)]];
	if (GroupVolume <= 0.f || !First) { return; }
	FLydAvspilling Playback;
	if (!Rules.Request(Sound, World->GetRealTimeSeconds(), Events, First->GetDuration(), Playback)) { return; }
	if (USoundBase* Asset = Sounds[FirstVariant[static_cast<int32>(Sound)] + Playback.Variant])
	{
		// bIsUISound er sant som standard, saa lyden spilles ferdig ogsaa naar runden stopper for kortene.
		UGameplayStatics::PlaySound2D(this, Asset, Playback.Volume * GroupVolume, Playback.Pitch);
		UE_LOG(LogLyd, Verbose, TEXT("LYD %s samtidig=%d"), *Asset->GetName(), Rules.GetVoices(World->GetRealTimeSeconds()));
	}
}

void UHordeLyd::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FLydBilde Now;
	if (!Read(Now))
	{
		bHasLast = false;
		return;
	}
	if (bHasLast) { LydVakt::Compare(Last, Now, [this](ELyd Sound, int32 Events) { Play(Sound, Events); }); }
	Last = Now;
	bHasLast = true;
}

bool UHordeLyd::Read(FLydBilde& Out)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	const AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	const APickupManager* Pickups = GameMode ? GameMode->GetPickups() : nullptr;
	const AAbilityManager* Abilities = GameMode ? GameMode->GetAbilities() : nullptr;
	if (!Ildri || !Horde || !Pickups || !Abilities) { return false; }

	AMenyActor* Menu = GameMode->GetMenu();
	if (Menu && !bHearsPicks)
	{
		bHearsPicks = true;
		Menu->OnCardPicked.AddWeakLambda(this, [this](int32 Index) { ++Picks; Picked = Index; });
	}
	Out.bRun = !Menu || !Menu->IsBeforeRun();
	Out.RunTime = GameMode->GetRunTime();
	Out.Element = Ildri->GetElement();
	Out.Casts = Ildri->GetCastCount();
	Out.Kills = Horde->GetKillCount();
	Out.BasicDamage = Horde->GetDamageDone(EHordeDamage::Basic);
	const FHordeHendelser& Events = Horde->GetEvents();
	Out.Waves = Events.Waves;
	Out.Echoes = Events.Echoes;
	Out.ScrapHits = Events.ScrapHits;
	Out.Burning = Horde->GetBurningFlowers();
	if (const AMeadowManager* Meadow = GameMode->GetMeadow()) { Out.Burning += Meadow->GetSim().GetBurningCount(); }
	Out.Health = Ildri->GetHealth();
	Out.Level = Pickups->GetProgress().GetLevel();
	Out.Exp = Pickups->GetProgress().GetExp();
	static_assert(AAbilityManager::NumSlots == UE_ARRAY_COUNT(Out.CooldownLeft), "En plass per evne");
	for (int32 Slot = 0; Slot < AAbilityManager::NumSlots; ++Slot)
	{
		Out.CooldownLeft[Slot] = Abilities->GetSlot(Slot).Cooldown.Left;
		Out.Abilities[Slot + 1] = Abilities->GetSlot(Slot).Ability;
	}
	if (const UHordeSelection* Selection = UHordeSelection::Get(this))
	{
		const TArray<FName>& Names = Selection->GetSelected().Abilities;
		if (Names.Num() > 0) { Out.Abilities[0] = Names[0]; }
	}
	Out.bBossWarning = Horde->GetBosses() && Horde->GetBosses()->GetAnnouncement(BossText) > 0.f;
	for (int32 Kind = static_cast<int32>(EHordeKind::Bellwether); Kind < EnemyKinds::Num; ++Kind)
	{
		Out.Bosses += Horde->GetSim().GetAliveCount(static_cast<EHordeKind>(Kind));
	}

	if (Menu)
	{
		const FMenyFlyt& Flow = Menu->GetFlow();
		Out.Side = static_cast<int32>(Flow.GetSide());
		Out.Marked = Flow.GetMarked();
		Out.Tab = static_cast<int32>(Flow.GetTab());
		Out.Figure = Menu->GetShownFigure();
		Out.OfferNumber = Menu->GetOfferNumber();
		Out.bMaxed = Menu->GetMaxed().IsOn();
		Out.bRevealed = Menu->GetReveal().IsOn() && Menu->GetReveal().GetTime() >= KortTider::RevealTurn;
		Out.Picks = Picks;
		Out.Picked = Picked;
		if (Flow.GetSide() == EMenyside::Upgrade) { Out.FusionCard = FindFusion(Menu->GetOffer()); }
		Out.bFusionInChest = Flow.GetSide() == EMenyside::Chest && FindFusion(Menu->GetChest()) != INDEX_NONE;
		const FMenyInnstillinger& Settings = Menu->GetSettings();
		Out.Setting = HashCombine(HashCombine(GetTypeHash(Settings.Master), GetTypeHash(Settings.Effects)), GetTypeHash(Settings.Music));
		Out.Setting = HashCombine(Out.Setting, Choices);
	}
	return true;
}
