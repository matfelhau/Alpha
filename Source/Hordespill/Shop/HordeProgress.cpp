#include "HordeProgress.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
	const TCHAR* const SlotName = TEXT("Progress");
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
	else { Open(FProgressStore(SlotName)); }
}

void UHordeProgress::Deinitialize()
{
	// Siste sjanse for en rundepremie som ikke ble lagret.
	if (bSaveFailed) { Save(Wallet); }
	Super::Deinitialize();
}

void UHordeProgress::Open(const FProgressStore& InStore)
{
	Store = InStore;
	Wallet = Store->Read();
	bSaveFailed = false;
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
	// En premie fra forrige runde kan vente paa aa bli lagret.
	if (bSaveFailed) { Save(Wallet); }
	RunBoons = Wallet.GetBoons();
	return RunBoons;
}

void UHordeProgress::EndRun(float Seconds)
{
	LastReward = FWallet::GetReward(Seconds);
	Wallet.Earn(LastReward);
	const bool bSpend = Seconds >= ShopRules::BoonSeconds && RunBoons.Num() > 0;
	if (bSpend) { Wallet.SpendBoons(RunBoons); }
	RunBoons.Reset();
	if (LastReward > 0 || bSpend) { Save(Wallet); }
}

void UHordeProgress::ShowSample()
{
	Store.Reset();
	bSaveFailed = false;
	Wallet = FWallet();
	Wallet.Starlight = 1240;
	Wallet.Moonglass = 300;
	Wallet.VitalityBoons = 1;
}
