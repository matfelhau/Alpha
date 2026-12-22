#include "HordeProgress.h"

#include "../HordeRoster.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "../Records/StatSample.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	const TCHAR* const SlotName = TEXT("Progress");
	const TCHAR* const StatSlot = TEXT("Statistics");
}

UHordeProgress* UHordeProgress::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return UGameInstance::GetSubsystem<UHordeProgress>(World ? World->GetGameInstance() : nullptr);
}

void UHordeProgress::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Bildene av menyene skal vise tall, og aldri roere framgangen til spilleren.
	if (FParse::Param(FCommandLine::Get(), TEXT("MenyBilder"))) { ShowSample(); }
	else
	{
		Open(FProgressStore(SlotName));
		OpenHistory(FStatStore(StatSlot));
	}
}

void UHordeProgress::Deinitialize()
{
	// Siste sjanse for en rundepremie eller en runde som ikke ble lagret.
	Retry();
	Super::Deinitialize();
}

void UHordeProgress::Open(const FProgressStore& InStore)
{
	Store = InStore;
	Progress = Store->Read();
	bSaveFailed = Store->IsWaiting();
	GiveStoryFigures();
}

void UHordeProgress::OpenHistory(const FStatStore& InStore)
{
	HistoryStore = InStore;
	History = HistoryStore->Read();
	bHistoryFailed = HistoryStore->IsWaiting();
}

void UHordeProgress::SaveHistory() { bHistoryFailed = HistoryStore.IsSet() && !(HistoryStore->Recover(History) && HistoryStore->Write(History)); }

void UHordeProgress::Retry()
{
	if (bSaveFailed) { SaveProgress(); }
	if (bHistoryFailed) { SaveHistory(); }
}

bool UHordeProgress::Save(const FProgress& Next)
{
	bSaveFailed = Store.IsSet() && !Store->Write(Next);
	return !bSaveFailed;
}

void UHordeProgress::SaveProgress()
{
	if (Store.IsSet() && !Store->Recover(Progress)) { bSaveFailed = true; }
	else { Save(Progress); }
}

bool UHordeProgress::Commit(const FProgress& Next)
{
	// Next bygger paa framgang uten historien. Den hentes foerst, og saa kan spilleren proeve igjen.
	if (Store.IsSet() && Store->IsWaiting())
	{
		SaveProgress();
		return false;
	}
	if (!Save(Next)) { return false; }
	Progress = Next;
	Retry();
	return true;
}

bool UHordeProgress::Buy(EShopItem Item)
{
	FProgress Next = Progress;
	return Next.Wallet.Buy(Item) && Commit(Next);
}

bool UHordeProgress::Exchange(int32 Amount)
{
	FProgress Next = Progress;
	return Next.Wallet.Exchange(Amount) && Commit(Next);
}

TArray<FSummonResult> UHordeProgress::Summon(ESummonBanner Banner, int32 Count)
{
	FProgress Next = Progress;
	FRandomStream Random(FMath::Rand32());
	TArray<FSummonResult> Results = Next.Summons.Summon(Next.Wallet, FSummonPool::FromRoster(UHordeRoster::Get()), Banner, Count, Random);
	if (Results.Num() > 0 && !Commit(Next)) { Results.Reset(); }
	return Results;
}

TOptional<FSummonResult> UHordeProgress::GiveCharacter(FName Character)
{
	FProgress Next = Progress;
	FSummonResult Result;
	if (!UHordeRoster::Get().Find(Character) || !Next.Summons.Give(Next.Wallet, Character, Result) || !Commit(Next)) { return {}; }
	return Result;
}

bool UHordeProgress::SetChallenge(EChallenge Rule, bool bOn)
{
	FProgress Next = Progress;
	Next.Challenges.Set(Rule, bOn);
	return Next.Challenges.Chosen == Progress.Challenges.Chosen || Commit(Next);
}

void UHordeProgress::GiveStoryFigures()
{
	for (int32 Chapter = 0; Chapter < StoryData::GetChapters().Num(); ++Chapter)
	{
		const FName Figure(StoryData::GetChapters()[Chapter].Figure);
		if (Progress.Story.IsChapterDone(Chapter) && !Progress.Summons.Gifts.Contains(Figure)) { GiveCharacter(Figure); }
	}
}

void UHordeProgress::FinishStory(FStoryResult& Result)
{
	Result.Finish = Progress.Story.Finish(Result.Chapter, Result.Run, Result.Stars, Result.Seconds);
	Progress.Wallet.Earn(Result.Finish.Starlight);
	SaveProgress();
	const FStoryChapter* Chapter = StoryData::FindChapter(Result.Chapter);
	if (Chapter && Progress.Story.IsChapterDone(Result.Chapter)) { Result.Gift = GiveCharacter(FName(Chapter->Figure)); }
}

TArray<EHordeKind> UHordeProgress::GetRushBosses() const
{
	TArray<EHordeKind> Bosses = RushRules::GetBosses();
	Bosses.RemoveAll([this](EHordeKind Boss) { return History.Records.GetEnemy(Boss).Met.GetTicks() == 0; });
	return Bosses;
}

bool UHordeProgress::IsRushOpen() const
{
	return History.Records.GetEnemy(EHordeKind::Bellwether).Kills > 0 && History.Records.GetEnemy(EHordeKind::MotherLantern).Kills > 0;
}

void UHordeProgress::FinishRush(FRushResult& Result, FName Character)
{
	Result.Before = History.Records.Rush;
	TArray<FRushWin> Wins;
	for (const FRushTime& Time : Result.Times)
	{
		if (Time.bDefeated) { Wins.Add({ RecordRules::GetKey(Time.Boss), Time.Seconds }); }
	}
	if (Wins.Num() == 0) { return; }
	Result.bNewBest = History.Records.Rush.Add(Wins, Result.bCleared, Character);
	SaveHistory();
}

FSummonSaving UHordeProgress::GetSaving() const
{
	return Progress.Summons.GetSaving(Progress.Wallet, FSummonPool::FromRoster(UHordeRoster::Get()));
}

bool UHordeProgress::SetSummonTarget(ESummonBanner Banner, FName Target)
{
	FProgress Next = Progress;
	return Next.Summons.SetTarget(FSummonPool::FromRoster(UHordeRoster::Get()), Banner, Target) && Commit(Next);
}

bool UHordeProgress::BuyFourStar(FName Weapon)
{
	FProgress Next = Progress;
	return Next.Summons.BuyFourStar(Next.Wallet, FSummonPool::FromRoster(UHordeRoster::Get()), Weapon) && Commit(Next);
}

bool UHordeProgress::Temper(FName Weapon)
{
	FProgress Next = Progress;
	return Next.Summons.Temper(Next.Wallet, Weapon) && Commit(Next);
}

bool UHordeProgress::UpgradeTalent(FName Figure, int32 Talent)
{
	FProgress Next = Progress;
	return Next.Talents.Upgrade(Figure, Talent, Next.Wallet.Embers, TalentRules::IsReady(Figure, Talent)) && Commit(Next);
}

bool UHordeProgress::GrantGoal(FName Goal, int32 Starlight)
{
	if (Progress.PaidGoals.Contains(Goal)) { return true; }
	FProgress Next = Progress;
	Next.PaidGoals.Add(Goal);
	Next.Wallet.Earn(Starlight);
	return Commit(Next);
}

const TArray<EHordeUpgrade>& UHordeProgress::BeginRun()
{
	// En premie eller en runde fra sist kan vente paa aa bli lagret.
	Retry();
	RunBonus = 0;
	RunBoons = Progress.Wallet.GetBoons();
	BestBeforeRun = History.Records.Longest.Seconds;
	bLastCounted = false;
	return RunBoons;
}

void UHordeProgress::EndRun(const FRunRecord& Run, float Factor)
{
	const FDateTime Now = FDateTime::Now();
	const FUnlockBase Before = FUnlockBase::Read(History.Records, History.Stats);
	const bool bRecorded = History.Records.Add(Run, Now);
	const bool bCounted = History.Stats.Add(Run, Now);
	bLastCounted = bCounted;
	LastUnlocks = FUnlockBase::Compare(Before, FUnlockBase::Read(History.Records, History.Stats));
	// Gaar det ikke naa, proeves det igjen foer neste runde.
	if (bRecorded || bCounted || bHistoryFailed) { SaveHistory(); }

	LastReward = FWallet::GetReward(Run.Seconds * Factor);
	LastBonus = RunBonus;
	RunBonus = 0;
	Progress.Wallet.Earn(LastReward + LastBonus);
	if (LastReward > 0) { Progress.Summons.Welcome(); }
	const bool bSpend = Run.Seconds >= ShopRules::BoonSeconds && RunBoons.Num() > 0;
	if (bSpend) { Progress.Wallet.SpendBoons(RunBoons); }
	RunBoons.Reset();
	if (LastReward > 0 || LastBonus > 0 || bSpend) { SaveProgress(); }
}

void UHordeProgress::ShowSample()
{
	Store.Reset();
	HistoryStore.Reset();
	bSaveFailed = false;
	bHistoryFailed = false;
	Progress = FProgress();
	Progress.Wallet.Starlight = 1240;
	Progress.Wallet.Embers = 240;
	Progress.Wallet.Moonglass = 300;
	Progress.Wallet.VitalityBoons = 1;
	Progress.Wallet.Shards = 26;

	FRecordBook& Records = History.Records;
	Records = FRecordBook();
	Records.Characters.Add(TEXT("juniper"), FCharacterRecord{ 19, 848.f, 29310, 14 });
	Records.Characters.Add(TEXT("aurora"), FCharacterRecord{ 15, 692.f, 21904, 9 });
	Records.Characters.Add(TEXT("lyric"), FCharacterRecord{ 8, 587.f, 10268, 4 });
	Records.Longest = FBestRun{ TEXT("juniper"), 848.f, 26, 5214, { RecordRules::GetKey(EHordeKind::Bellwether), RecordRules::GetKey(EHordeKind::MotherLantern) } };
	Records.Rush.Add({ { RecordRules::GetKey(EHordeKind::Bellwether), 42.f }, { RecordRules::GetKey(EHordeKind::MotherLantern), 78.f } }, true, TEXT("juniper"));
	BestBeforeRun = Records.Longest.Seconds;
	Records.Seconds = 22320.0;
	const FDateTime Met(2026, 12, 22);
	// Drap, flest i en runde, raskest, tap, beste figur. Lampwisp er ikke moett.
	auto Meet = [&Records, &Met](EHordeKind Kind, int32 Kills, int32 Most, float Fastest, int32 Losses, const TCHAR* Best) { Records.Enemies.Add(RecordRules::GetKey(Kind), FEnemyRecord{ Kills, Most, Fastest, Losses, FName(Best), Met }); };
	Meet(EHordeKind::Gloamling, 48811, 3950, 0.f, 0, TEXT("juniper"));
	Meet(EHordeKind::Skitter, 9836, 912, 0.f, 0, TEXT("aurora"));
	Meet(EHordeKind::Thornback, 604, 41, 0.f, 0, TEXT("lyric"));
	Meet(EHordeKind::Lancer, 2204, 188, 0.f, 0, TEXT("juniper"));
	Meet(EHordeKind::Bellwether, 19, 2, 41.f, 3, TEXT("juniper"));
	Meet(EHordeKind::MotherLantern, 8, 1, 67.f, 2, TEXT("aurora"));
	History.Stats = StatSample::Make();
}
