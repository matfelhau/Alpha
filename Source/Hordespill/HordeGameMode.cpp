#include "HordeGameMode.h"

#include "AbilityManager.h"
#include "ArenaActor.h"
#include "BossManager.h"
#include "ChordManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Evner/BlazeManager.h"
#include "Evner/GardenManager.h"
#include "Evner/InkManager.h"
#include "Evner/NightManager.h"
#include "Evner/PetalManager.h"
#include "Evner/RainManager.h"
#include "Evner/TeamManager.h"
#include "FireballManager.h"
#include "GameText.h"
#include "HordeHUD.h"
#include "HordeManager.h"
#include "HordeRoster.h"
#include "IldriPawn.h"
#include "LandskapActor.h"
#include "Lyd/HordeMusikk.h"
#include "Meny/InnstillingLagring.h"
#include "Meadow/MeadowManager.h"
#include "Meny/Lag/RundeLagSystem.h"
#include "Meny/MenyActor.h"
#include "PickupManager.h"
#include "Records/CardList.h"
#include "Records/RecordBook.h"
#include "Shop/HordeProgress.h"
#include "SlashManager.h"
#include "Stats/CharacterStats.h"
#include "Story/StoryManager.h"
#include "Upgrades/HordeUpgrades.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

DEFINE_LOG_CATEGORY_STATIC(LogHordespill, Log, All);

namespace
{
	constexpr float BenchWarmup = 6.f;
	constexpr float BenchMeasure = 10.f;
}

AHordeGameMode::AHordeGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	DefaultPawnClass = AIldriPawn::StaticClass();
	HUDClass = AHordeHUD::StaticClass();
}

TArray<AActor*> AHordeGameMode::GetRunActors() const
{
	TArray<AActor*> Actors;
	Actors.Add(Horde.Get());
	Actors.Add(Fireballs.Get());
	Actors.Add(Chords.Get());
	Actors.Add(Slashes.Get());
	Actors.Add(Abilities.Get());
	Actors.Add(Meadow.Get());
	Actors.Add(Garden.Get());
	Actors.Add(Blaze.Get());
	Actors.Add(Petals.Get());
	Actors.Add(Rain.Get());
	Actors.Add(Night.Get());
	Actors.Add(Ink.Get());
	Actors.Add(Team.Get());
	Actors.Add(Pickups.Get());
	Actors.Add(StoryMarks.Get());
	return Actors;
}

void AHordeGameMode::StartPlay()
{
	UWorld* World = GetWorld();
	Upgrades = NewObject<UHordeUpgrades>(this);
	// Landskapet trenger skogpakken. -HordeArena viser den gamle arenaen.
	if (ALandskapActor::IsAvailable() && !FParse::Param(FCommandLine::Get(), TEXT("HordeArena"))) { Arena = World->SpawnActor<ALandskapActor>(); }
	else { Arena = World->SpawnActor<AArenaActor>(); }
	Horde = World->SpawnActor<AHordeManager>();
	Fireballs = World->SpawnActor<AFireballManager>();
	Chords = World->SpawnActor<AChordManager>();
	Slashes = World->SpawnActor<ASlashManager>();
	Abilities = World->SpawnActor<AAbilityManager>();
	Meadow = World->SpawnActor<AMeadowManager>();
	Garden = World->SpawnActor<AGardenManager>();
	Blaze = World->SpawnActor<ABlazeManager>();
	Petals = World->SpawnActor<APetalManager>();
	Rain = World->SpawnActor<ARainManager>();
	Night = World->SpawnActor<ANightManager>();
	Ink = World->SpawnActor<AInkManager>();
	Team = World->SpawnActor<ATeamManager>();
	Pickups = World->SpawnActor<APickupManager>();
	StoryMarks = World->SpawnActor<AStoryManager>();
	Super::StartPlay();
	if (AMenyActor::IsWanted()) { Menu = World->SpawnActor<AMenyActor>(); }
	Upgrades->SetMenu(Menu);
	Upgrades->ResetForRun();

	// -HordeBench=100,500,1000 maaler bildetid med fast bestand og avslutter.
	// -HordeShots=3,10,30 tar skjermbilder etter saa mange sekunder. -HordeQuit avslutter etterpaa.
	FString List;
	TArray<FString> Parts;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeBench="), List, false))
	{
		List.ParseIntoArray(Parts, TEXT(","));
		for (const FString& Part : Parts) { BenchCounts.Add(FCString::Atoi(*Part)); }
	}
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeShots="), List, false))
	{
		List.ParseIntoArray(Parts, TEXT(","));
		for (const FString& Part : Parts) { ShotTimes.Add(FCString::Atof(*Part)); }
		ShotTimes.Sort();
	}
	if (GEngine && GEngine->GameViewport)
	{
		if (const TSharedPtr<SWindow> Window = GEngine->GameViewport->GetWindow()) { Window->SetTitle(FText::FromString(GameText::WindowTitle)); }
	}
	bQuitAfterShots = FParse::Param(FCommandLine::Get(), TEXT("HordeQuit"));
	// -HordeLogg skriver spillerens posisjon to ganger i sekundet. Automatiske kjoeringer skal ikke stoppe uten fokus.
	bLogMovement = FParse::Param(FCommandLine::Get(), TEXT("HordeLogg"));
	bPauseWithoutFocus = BenchCounts.Num() == 0 && ShotTimes.Num() == 0 && !AMenyActor::IsPhotographing() && !FParse::Param(FCommandLine::Get(), TEXT("HordeAuto")) && FApp::CanEverRender();
	if (bPauseWithoutFocus && GEngine && GEngine->GameViewport)
	{
		if (const TSharedPtr<SWindow> Window = GEngine->GameViewport->GetWindow()) { Window->HACK_ForceToFront(); }
	}
}

AHordeGameMode* AHordeGameMode::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetAuthGameMode<AHordeGameMode>() : nullptr;
}

AIldriPawn* AHordeGameMode::GetIldri() const
{
	return Cast<AIldriPawn>(UGameplayStatics::GetPlayerPawn(this, 0));
}

void AHordeGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bPauseWithoutFocus) { TickFocus(); }
	if (GetWorld()->IsPaused() || (Menu && Menu->IsBeforeRun())) { return; }
	AIldriPawn* Ildri = GetIldri();
	if (!Ildri) { return; }

	if (!bFlagsApplied)
	{
		bFlagsApplied = true;
		const bool bBench = BenchCounts.Num() > 0;
		Ildri->SetAutopilot(bBench || FParse::Param(FCommandLine::Get(), TEXT("HordeAuto")));
		// -HordeTraining=fiende,antall,boss,nivaa i tall, til bilder. 0,40,-1,10 er 40 Gloamling uten boss paa nivaa 10.
		FString Wanted;
		TArray<FString> Words;
		if (FParse::Value(FCommandLine::Get(), TEXT("HordeTraining="), Wanted, false) && Wanted.ParseIntoArray(Words, TEXT(",")) == 4)
		{
			FTrainingSetup Setup;
			Setup.Enemy = static_cast<EHordeKind>(FMath::Clamp(FCString::Atoi(*Words[0]), 0, static_cast<int32>(EHordeKind::Lampwisp)));
			Setup.Count = FMath::Clamp(FCString::Atoi(*Words[1]), 0, 300);
			const EHordeKind Boss = static_cast<EHordeKind>(FMath::Clamp(FCString::Atoi(*Words[2]), 0, static_cast<int32>(EHordeKind::Count)));
			Setup.Boss = EnemyKinds::IsBoss(Boss) ? Boss : EHordeKind::Count;
			Setup.Level = FMath::Clamp(FCString::Atoi(*Words[3]), 1, 30);
			SetTraining(Setup);
			RestartRun();
		}
		// Reglene leses naar runden starter, og en automatisk runde har alt startet.
		if (!Menu && FString(FCommandLine::Get()).Contains(TEXT("HordeRegler="))) { RestartRun(); }
		// -HordeHistorie=kapittel,runde fra 1, til proever og bilder.
		if (FParse::Value(FCommandLine::Get(), TEXT("HordeHistorie="), Wanted, false) && Wanted.ParseIntoArray(Words, TEXT(",")) == 2 && SetStory(FCString::Atoi(*Words[0]) - 1, FCString::Atoi(*Words[1]) - 1)) { RestartRun(); }
		// -HordeBossRush starter Boss Rush med alle bossene, til proever og bilder.
		if (FParse::Param(FCommandLine::Get(), TEXT("HordeBossRush")) && SetBossRush()) { RestartRun(); }
		Ildri->SetInvulnerable(bBench || FParse::Param(FCommandLine::Get(), TEXT("HordeGod")));
	}
	// Musikken gaar videre i pausen, saa takten i spillet dras inn paa den igjen etterpaa.
	const UHordeMusikk* Music = GetWorld()->GetSubsystem<UHordeMusikk>();
	const double Beats = static_cast<double>(Beat.GetBeat()) + Beat.GetAge() / Beat.GetBeatLength();
	Beat.Advance(Music ? static_cast<float>(DeltaSeconds * Music->GetBeatRate(Beats)) : DeltaSeconds);
	if (!bRunOver)
	{
		RunTime += DeltaSeconds;
		FString Boss;
		float Left = 0.f;
		if (const ABossManager* Bosses = Horde->GetBosses()) { Bosses->GetBossBar(Boss, Left); }
		RunLog.Update(RunTime, Horde->GetKillCount(), FVector2f(FVector2D(Ildri->GetActorLocation())), Boss);
		FRunMoment Moment;
		Moment.Time = RunTime;
		Moment.Kills = Horde->GetKillCount();
		Moment.Alive = Horde->GetAliveCount();
		Moment.Damage = GetPlayerDamage();
		Moment.Place = FVector2f(FVector2D(Ildri->GetActorLocation()));
		Moment.Health = Ildri->GetHealth();
		Moment.MaxHealth = Ildri->GetMaxHealth();
		Moment.bBoss = !Boss.IsEmpty();
		Moment.BiggestHit = Horde->GetBiggestHit();
		// Rekken nullstilles foerst etter det foerste bildet i en ny runde.
		if (const URundeLagSystem* Lag = RunTime > 0.5f ? URundeLagSystem::Get(this) : nullptr) { Moment.BestStreak = Lag->GetBestStreak(); }
		Counter.Update(Moment);
		CountCards();
		TickStory(DeltaSeconds);
		if (Rush.Step(DeltaSeconds, RunLog.GetBosses())) { FinishRun(); }
		EHordeKind Fallen = EHordeKind::Count;
		if (Rush.TakeCard(Fallen))
		{
			Upgrades->AddBossCard(Fallen);
			NotifyLevelsGained(1);
		}
	}
	MovementLogTime += DeltaSeconds;
	if (bLogMovement && MovementLogTime >= 0.5f)
	{
		MovementLogTime = 0.f;
		UE_LOG(LogHordespill, Display, TEXT("POSISJON x=%.0f y=%.0f tid=%.1f liv=%.0f slutt=%d"), Ildri->GetActorLocation().X, Ildri->GetActorLocation().Y, RunTime, Ildri->GetHealth(), bRunOver ? 1 : 0);
	}
	if (BenchCounts.Num() > 0) { TickBenchmark(DeltaSeconds); }
	if (ShotTimes.Num() > 0) { TickScreenshots(); }
}

float AHordeGameMode::RollCrit()
{
	return CharacterStats::RollCrit(CritRandom, GetFactors());
}

void AHordeGameMode::NotifyPlayerDied()
{
	if (bRunOver) { return; }
	Story.Fail();
	Rush.Fail();
	FinishRun();
}

bool AHordeGameMode::SetStory(int32 Chapter, int32 Run)
{
	if (!StoryData::FindRun(Chapter, Run)) { return false; }
	StoryChapter = Chapter;
	StoryRun = Run;
	bTraining = false;
	bRushChosen = false;
	return true;
}

TArray<EHordeKind> AHordeGameMode::GetRushBosses() const
{
	// Automatiske kjoeringer uten menyer har ingen framgang, og faar alle.
	const UHordeProgress* Progress = Menu ? UHordeProgress::Get(this) : nullptr;
	return Progress ? Progress->GetRushBosses() : RushRules::GetBosses();
}

bool AHordeGameMode::SetBossRush()
{
	if (GetRushBosses().Num() == 0) { return false; }
	EndStory();
	bTraining = false;
	bRushChosen = true;
	return true;
}

void AHordeGameMode::TickStory(float DeltaSeconds)
{
	const FStoryRun* Data = Story.GetRun();
	const AIldriPawn* Ildri = GetIldri();
	if (!Data || !Ildri) { return; }
	FStoryMoment Moment;
	Moment.RunTime = RunTime;
	Moment.Player = FVector2f(FVector2D(Ildri->GetActorLocation()));
	Moment.Kills = Horde->GetKillCount();
	Moment.bBossDown = Data->Boss != EHordeKind::Count && Horde->GetKillCount(Data->Boss) > 0;
	if (Story.Step(DeltaSeconds, Moment)) { FinishRun(); }
}

void AHordeGameMode::RecordStory()
{
	if (!Story.IsActive() || StoryResult.Run != INDEX_NONE) { return; }
	StoryResult.Chapter = Story.GetChapterIndex();
	StoryResult.Run = Story.GetRunIndex();
	StoryResult.Stars = Story.GetStars();
	StoryResult.Seconds = Story.GetTime();
	StoryResult.bCleared = Story.IsCleared();
	StoryResult.bFell = Story.HasFallen();
	UE_LOG(LogHordespill, Display, TEXT("HISTORIE kapittel=%d runde=%d klart=%d stjerner=%d tid=%.1f"), StoryResult.Chapter + 1, StoryResult.Run + 1, StoryResult.bCleared ? 1 : 0, StoryResult.Stars, StoryResult.Seconds);
	// Automatiske kjoeringer uten menyer lagrer ingenting.
	UHordeProgress* Progress = Menu && StoryResult.bCleared ? UHordeProgress::Get(this) : nullptr;
	if (Progress) { Progress->FinishStory(StoryResult); }
}

void AHordeGameMode::RecordRush()
{
	if (!Rush.IsActive() || RushResult.Times.Num() > 0) { return; }
	RushResult.Times = Rush.GetTimes();
	RushResult.bCleared = Rush.IsCleared();
	RushResult.Total = Rush.GetTotal();
	UE_LOG(LogHordespill, Display, TEXT("BOSS RUSH slaatt=%d av=%d tid=%.1f runde=%.1f"), Rush.GetDone(), Rush.GetNeeded(), RushResult.Total, RunTime);
	// Automatiske kjoeringer uten menyer lagrer ingenting.
	UHordeProgress* Progress = Menu ? UHordeProgress::Get(this) : nullptr;
	const UHordeSelection* Selection = UHordeSelection::Get(this);
	if (Progress) { Progress->FinishRush(RushResult, Selection ? Selection->GetSelected().Id : FName()); }
}

void AHordeGameMode::FinishRun()
{
	if (bRunOver) { return; }
	bRunOver = true;
	RunLog.Finish(RunTime, Horde->GetKillCount());
	RewardRun();
	Upgrades->NotifyPlayerDied();
	UE_LOG(LogHordespill, Display, TEXT("RUNDE SLUTT tid=%.1f drept=%d levende=%d"), RunTime, Horde->GetKillCount(), Horde->GetAliveCount());
	if (Menu) { Menu->NotifyPlayerDied(); }
}

void AHordeGameMode::EndRunEarly()
{
	if (bRunOver || !Menu || !Horde) { return; }
	RunLog.Finish(RunTime, Horde->GetKillCount());
	// Foer runden er over, saa den ikke foeres som et tap.
	RewardRun();
	bEndedEarly = true;
	bRunOver = true;
	Upgrades->NotifyPlayerDied();
	UE_LOG(LogHordespill, Display, TEXT("RUNDE AVSLUTTET tid=%.1f drept=%d"), RunTime, Horde->GetKillCount());
	Menu->NotifyPlayerDied();
}

int32 AHordeGameMode::GetReward() const { return bRunIsTraining ? 0 : FWallet::GetReward(RunTime * GetRewardFactor()); }

// Tillegget for reglene ganges med det Danger Level gir.
float AHordeGameMode::GetRewardFactor() const { return (Horde ? Horde->GetDanger().GetAverageReward() : 1.f) * Challenges.GetReward(); }

const FUpgradeFactors& AHordeGameMode::GetFactors() const
{
	static const FUpgradeFactors None;
	return Upgrades ? Upgrades->GetFactors() : None;
}

void AHordeGameMode::NotifyLevelsGained(int32 Levels)
{
	// Ytelsestesten skal maale det samme hver gang.
	if (BenchCounts.Num() == 0 && !bRunOver && !bTraining) { Upgrades->AddLevels(Levels); }
}

double AHordeGameMode::GetPlayerDamage() const
{
	double Sum = 0.0;
	for (const EHordeDamage Source : { EHordeDamage::Basic, EHordeDamage::Trail, EHordeDamage::Burst, EHordeDamage::Effect, EHordeDamage::AssistOne, EHordeDamage::AssistTwo }) { Sum += Horde->GetDamageDone(Source); }
	return Sum;
}

void AHordeGameMode::CountDamage(FRunRecord& Run) const
{
	const FHordeCharacter* Character = UHordeRoster::Get().Find(Run.Character);
	if (!Character || !Horde) { return; }
	const EHordeDamage Sources[] = { EHordeDamage::Basic, EHordeDamage::Trail, EHordeDamage::Burst };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Sources); ++Index)
	{
		if (Character->Abilities.IsValidIndex(Index)) { Run.Tally.Damage.FindOrAdd(Character->Abilities[Index]) += Horde->GetDamageDone(Sources[Index]); }
	}
	// Effekten er lagret under navnet paa elementet.
	EHordeElement Second = Run.Element;
	const bool bTwo = Upgrades && Upgrades->GetSecondElement(Second);
	Run.Tally.Damage.FindOrAdd(bTwo ? FName(RecordRules::CombinedKey) : RecordRules::GetKey(Run.Element)) += Horde->GetDamageDone(EHordeDamage::Effect);
	Run.Tally.Damage.FindOrAdd(RecordRules::TeamKey) += Horde->GetDamageDone(EHordeDamage::AssistOne) + Horde->GetDamageDone(EHordeDamage::AssistTwo);
}

void AHordeGameMode::CountCards()
{
	if (!Upgrades) { return; }
	FDamageSplit Split;
	Split.Trail = Horde->GetDamageDone(EHordeDamage::Trail);
	Split.Effects = Horde->GetDamageDone(EHordeDamage::Effect);
	Split.Attacks = GetPlayerDamage() - Split.Trail - Split.Effects;
	int32 Levels[static_cast<int32>(EHordeUpgrade::Count)];
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Levels); ++Index) { Levels[Index] = Upgrades->GetTaken(static_cast<EHordeUpgrade>(Index)); }
	CardWorth.Update(Split, Levels);
}

void AHordeGameMode::CountTeam(FRunRecord& Run) const
{
	const UHordeSelection* Selection = UHordeSelection::Get(this);
	if (!Selection || !Horde || Run.Character.IsNone()) { return; }
	// Laget kan bare byttes mellom rundene, saa det er det samme som da den startet.
	TArray<FName> Members = { Run.Character };
	Members.Append(Selection->GetHelpers());
	const double Helped[] = { Horde->GetDamageDone(EHordeDamage::AssistOne), Horde->GetDamageDone(EHordeDamage::AssistTwo) };
	for (int32 Index = 0; Index < FMath::Min(Members.Num(), 3); ++Index)
	{
		FRunMate& Mate = Run.Tally.Team.AddDefaulted_GetRef();
		Mate.Character = Members[Index];
		Mate.Element = RecordRules::GetKey(Index == 0 ? Run.Element : Selection->GetElement(Members[Index]));
		Mate.Damage = Index == 0 ? GetPlayerDamage() - Helped[0] - Helped[1] : Helped[Index - 1];
		Mate.Healed = Counter.GetHealing(Index);
	}
	EHordeElement Second = EHordeElement::Fire;
	const bool bSecond = Upgrades && Upgrades->GetSecondElement(Second) && Second == EHordeElement::Bloom;
	TeamShare::GiveFlowers(Run.Tally.Team, Horde->GetFlowerCount(), bSecond);
}

void AHordeGameMode::RewardRun()
{
	RecordStory();
	RecordRush();
	// Trening gir verken Starlight eller rekorder, og bruker ikke opp boons.
	if (bRewarded || bRunIsTraining || !Menu) { return; }
	bRewarded = true;
	UHordeProgress* Progress = UHordeProgress::Get(this);
	if (!Progress) { return; }
	FRunRecord Run;
	Run.Seconds = RunTime;
	const AIldriPawn* Player = GetIldri();
	Run.bStory = !IsEndless();
	Run.bDied = bRunOver && (!Run.bStory || (Player && !Player->IsAlive()));
	if (const UHordeSelection* Selection = UHordeSelection::Get(this))
	{
		Run.Character = Selection->GetSelected().Id;
		Run.Element = Selection->GetElement(Run.Character);
	}
	if (Pickups) { Run.Level = Pickups->GetProgress().GetLevel(); }
	if (Horde)
	{
		Run.Kills = Horde->GetKillCount();
		for (int32 Index = 0; Index < EnemyKinds::Num; ++Index) { Run.KillsByKind[Index] = Horde->GetKillCount(static_cast<EHordeKind>(Index)); }
	}
	for (const FRundeBosskamp& Boss : RunLog.GetBosses())
	{
		const EHordeKind Kind = Boss.Name == GameText::Bellwether ? EHordeKind::Bellwether : Boss.Name == GameText::MotherLantern ? EHordeKind::MotherLantern : EHordeKind::Count;
		Run.Fights.Add({ Kind, Boss.To - Boss.From, Boss.bDefeated, Boss.To });
	}
	TMap<FName, int32> Levels;
	for (int32 Index = 0; Upgrades && Index < static_cast<int32>(EHordeUpgrade::Count); ++Index)
	{
		const EHordeUpgrade Card = static_cast<EHordeUpgrade>(Index);
		Levels.Add(CardList::GetKey(Card, Run.Element), Upgrades->GetTaken(Card));
	}
	Run.Tally = Counter.Finish(Levels, Run.bDied);
	for (int32 Index = 0; Index < static_cast<int32>(EHordeUpgrade::Count); ++Index)
	{
		const EHordeUpgrade Card = static_cast<EHordeUpgrade>(Index);
		if (CardWorth.Get(Card) > 0.0) { Run.Tally.CardDamage.Add(CardList::GetKey(Card, Run.Element), CardWorth.Get(Card)); }
	}
	CountDamage(Run);
	CountTeam(Run);
	if (Horde)
	{
		Run.Tally.Add(ERunSum::Flowers, Horde->GetFlowerCount());
		int32 Bosses = 0;
		for (int32 Index = 0; Index < EnemyKinds::Num; ++Index) { Bosses += EnemyKinds::IsBoss(static_cast<EHordeKind>(Index)) && Run.KillsByKind[Index] > 0 ? 1 : 0; }
		Run.Tally.Reach(ERunPeak::Bosses, Bosses);
	}
	Progress->EndRun(Run, GetRewardFactor());
}

void AHordeGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	// Vinduet kan lukkes midt i en runde.
	RewardRun();
	Super::EndPlay(Reason);
}

void AHordeGameMode::OpenPauseMenu()
{
	if (Menu) { Menu->Back(); }
	else { UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false); }
}

void AHordeGameMode::RestartRun()
{
	// En runde som avbrytes fra pausen, teller ogsaa.
	RewardRun();
	RunTime = 0.f;
	bRunOver = false;
	bEndedEarly = false;
	bRewarded = false;
	// Foer horden nullstilles, for reglene bestemmer hvordan den starter.
	const UHordeProgress* Saved = Menu && !bTraining && !GetChosenStory() && !bRushChosen && bChallengesAllowed ? UHordeProgress::Get(this) : nullptr;
	Challenges = Saved ? Saved->GetChallenges() : FChallenges();
	// -HordeRegler=1,2,4,8 lagt sammen, til bilder og proeving uten meny.
	if (!Menu && FParse::Value(FCommandLine::Get(), TEXT("HordeRegler="), Challenges.Chosen)) { Challenges.Limit(); }
	RunLog.Reset();
	Counter.Reset();
	CardWorth.Reset();
	// Foer horden, som leser maalet.
	StoryResult = FStoryResult();
	RushResult = FRushResult();
	const FStoryRun* Chosen = GetChosenStory();
	if (Chosen || bRushChosen || !IsEndless())
	{
		FHordePlan Plan;
		if (Chosen)
		{
			Plan.bStages = false;
			Plan.bBosses = false;
			Plan.Boss = Chosen->Boss;
			Plan.BossTime = Chosen->BossSeconds;
		}
		else if (bRushChosen)
		{
			Plan.bStages = false;
			Plan.bBosses = false;
			Plan.bHorde = false;
			Plan.Queue = GetRushBosses();
			Plan.BossTime = RushRules::First;
			Plan.QueuePause = RushRules::Pause;
		}
		Horde->SetPlan(Plan);
	}
	if (Chosen) { Story.Start(StoryChapter, StoryRun, *Chosen); }
	else { Story.Stop(); }
	if (bRushChosen) { Rush.Start(GetRushBosses()); }
	else { Rush.Stop(); }
	StoryMarks->ResetForRun();
	Horde->ResetForRun();
	Fireballs->ResetForRun();
	Chords->ResetForRun();
	Slashes->ResetForRun();
	Abilities->ResetForRun();
	Meadow->ResetForRun();
	Garden->ResetForRun();
	Blaze->ResetForRun();
	Petals->ResetForRun();
	Rain->ResetForRun();
	Night->ResetForRun();
	Ink->ResetForRun();
	Team->ResetForRun();
	Beat.Reset();
	Pickups->ResetForRun();
	bRunIsTraining = bTraining;
	PreparePlayer();
	if (bTraining)
	{
		// Kortene man ville hatt paa dette nivaaet, tilfeldig valgt.
		Pickups->SetLevel(Training.Level);
		Upgrades->GrantRandom(Training.Level - 1);
		// En gang til, saa livet ogsaa er fullt etter kortene.
		if (AIldriPawn* Ildri = GetIldri()) { Ildri->ResetForRun(); }
	}
	UE_LOG(LogHordespill, Display, TEXT("NY RUNDE"));
}

void AHordeGameMode::PreparePlayer()
{
	UHordeProgress* Progress = Menu && !bTraining ? UHordeProgress::Get(this) : nullptr;
	const TConstArrayView<EHordeUpgrade> Boons = Progress ? TConstArrayView<EHordeUpgrade>(Progress->BeginRun()) : TConstArrayView<EHordeUpgrade>();
	// Foerst, saa figuren starter med riktig liv.
	Upgrades->ResetForRun(Boons);
	CritRandom.Initialize(FMath::Rand());
	if (AIldriPawn* Ildri = GetIldri()) { Ildri->ResetForRun(); }
	UE_LOG(LogHordespill, Display, TEXT("KLAR boons=%d liv=%.0f"), Boons.Num(), GetIldri() ? GetIldri()->GetHealth() : 0.f);
}

void AHordeGameMode::TickBenchmark(float DeltaSeconds)
{
	if (BenchIndex < 0)
	{
		BenchIndex = 0;
		BenchTime = 0.f;
		Horde->SetFixedPopulation(BenchCounts[0]);
		return;
	}
	const float RealDelta = FApp::GetDeltaTime();
	BenchTime += RealDelta;
	if (BenchTime > BenchWarmup) { BenchFrames.Add(RealDelta * 1000.f); }
	if (BenchTime < BenchWarmup + BenchMeasure) { return; }

	BenchFrames.Sort();
	double Sum = 0.0;
	for (const float Ms : BenchFrames) { Sum += Ms; }
	const double Average = Sum / FMath::Max(1, BenchFrames.Num());
	const float P99 = BenchFrames[FMath::Min(BenchFrames.Num() - 1, FMath::FloorToInt(BenchFrames.Num() * 0.99f))];
	UE_LOG(LogHordespill, Display, TEXT("BENCH maal=%d levende=%d snittFPS=%.1f snittMs=%.2f p99Ms=%.2f ruter=%d"),
		BenchCounts[BenchIndex], Horde->GetAliveCount(), 1000.0 / Average, Average, P99, BenchFrames.Num());

	BenchFrames.Reset();
	BenchTime = 0.f;
	if (++BenchIndex >= BenchCounts.Num())
	{
		BenchCounts.Reset();
		FPlatformMisc::RequestExit(false);
		return;
	}
	Horde->SetFixedPopulation(BenchCounts[BenchIndex]);
}

void AHordeGameMode::TickScreenshots()
{
	ShotClock += FApp::GetDeltaTime();
	if (ShotClock < ShotTimes[0]) { return; }
	// Hele sekunder heter bilde_006, og hundredeler imellom bilde_006_25.
	const int32 Hundredths = FMath::RoundToInt(ShotTimes[0] * 100.f);
	const FString Part = Hundredths % 100 == 0 ? FString() : FString::Printf(TEXT("_%02d"), Hundredths % 100);
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Skjermbilder/bilde_%03d%s.png"), Hundredths / 100, *Part));
	FScreenshotRequest::RequestScreenshot(File, true, false);
	UE_LOG(LogHordespill, Display, TEXT("SKJERMBILDE %s levende=%d drept=%d liv=%.0f"), *File, Horde->GetAliveCount(), Horde->GetKillCount(), GetIldri()->GetHealth());
	ShotTimes.RemoveAt(0);
	if (ShotTimes.Num() == 0 && bQuitAfterShots)
	{
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, [] { FPlatformMisc::RequestExit(false); }, 2.f, false);
	}
}

void AHordeGameMode::TickFocus()
{
	// I menyene staar runden stille uansett, og pausemenyen eier sin egen pause.
	if (Menu && Menu->IsBeforeRun()) { return; }
	const URundeLagSystem* Lag = URundeLagSystem::Get(this);
	const bool bCountingDown = Lag && Lag->IsCountingDown();
	const bool bShouldPause = UInnstillingLagring::IsAway() || (Menu && Menu->IsPaused()) || bCountingDown;
	if (bShouldPause == GetWorld()->IsPaused()) { return; }
	UGameplayStatics::SetGamePaused(this, bShouldPause);
	UE_LOG(LogHordespill, Display, TEXT("%s"), bShouldPause ? TEXT("PAUSE uten fokus") : TEXT("FORTSETTER med fokus"));
}
