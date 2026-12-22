#include "HordeProgress.h"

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
	Wallet = Store->Read();
	bSaveFailed = false;
}

void UHordeProgress::OpenHistory(const FStatStore& InStore)
{
	HistoryStore = InStore;
	History = HistoryStore->Read();
	bHistoryFailed = false;
}

void UHordeProgress::SaveHistory() { bHistoryFailed = HistoryStore.IsSet() && !HistoryStore->Write(History); }

void UHordeProgress::Retry()
{
	if (bSaveFailed) { Save(Wallet); }
	if (bHistoryFailed) { SaveHistory(); }
}

bool UHordeProgress::Save(const FWallet& Next)
{
	bSaveFailed = Store.IsSet() && !Store->Write(Next);
	return !bSaveFailed;
}

bool UHordeProgress::Commit(const FWallet& Next)
{
	if (!Save(Next)) { return false; }
	Wallet = Next;
	Retry();
	return true;
}

bool UHordeProgress::Buy(EShopItem Item)
{
	FWallet Next = Wallet;
	return Next.Buy(Item) && Commit(Next);
}

bool UHordeProgress::Exchange(int32 Amount)
{
	FWallet Next = Wallet;
	return Next.Exchange(Amount) && Commit(Next);
}

const TArray<EHordeUpgrade>& UHordeProgress::BeginRun()
{
	// En premie eller en runde fra sist kan vente paa aa bli lagret.
	Retry();
	RunBoons = Wallet.GetBoons();
	BestBeforeRun = History.Records.Longest.Seconds;
	bLastCounted = false;
	return RunBoons;
}

void UHordeProgress::EndRun(const FRunRecord& Run)
{
	const FDateTime Now = FDateTime::Now();
	const FUnlockBase Before = FUnlockBase::Read(History.Records, History.Stats);
	const bool bRecorded = History.Records.Add(Run, Now);
	const bool bCounted = History.Stats.Add(Run, Now);
	bLastCounted = bCounted;
	LastUnlocks = FUnlockBase::Compare(Before, FUnlockBase::Read(History.Records, History.Stats));
	// Gaar det ikke naa, proeves det igjen foer neste runde.
	if (bRecorded || bCounted || bHistoryFailed) { SaveHistory(); }

	LastReward = FWallet::GetReward(Run.Seconds);
	Wallet.Earn(LastReward);
	const bool bSpend = Run.Seconds >= ShopRules::BoonSeconds && RunBoons.Num() > 0;
	if (bSpend) { Wallet.SpendBoons(RunBoons); }
	RunBoons.Reset();
	if (LastReward > 0 || bSpend) { Save(Wallet); }
}

void UHordeProgress::ShowSample()
{
	Store.Reset();
	HistoryStore.Reset();
	bSaveFailed = false;
	bHistoryFailed = false;
	Wallet = FWallet();
	Wallet.Starlight = 1240;
	Wallet.Moonglass = 300;
	Wallet.VitalityBoons = 1;

	FRecordBook& Records = History.Records;
	Records = FRecordBook();
	Records.Characters.Add(TEXT("juniper"), FCharacterRecord{ 19, 848.f, 29310, 14 });
	Records.Characters.Add(TEXT("aurora"), FCharacterRecord{ 15, 692.f, 21904, 9 });
	Records.Characters.Add(TEXT("lyric"), FCharacterRecord{ 8, 587.f, 10268, 4 });
	Records.Longest = FBestRun{ TEXT("juniper"), 848.f, 26, 5214, { RecordRules::GetKey(EHordeKind::Bellwether), RecordRules::GetKey(EHordeKind::MotherLantern) } };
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
