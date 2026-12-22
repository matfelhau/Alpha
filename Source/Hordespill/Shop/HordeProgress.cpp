#include "HordeProgress.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "ProgressSaveGame.h"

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
	Wallet = UProgressSaveGame::Read(SlotName);
}

void UHordeProgress::Save() const
{
	if (bSaving) { UProgressSaveGame::Write(SlotName, Wallet); }
}

bool UHordeProgress::Buy(EShopItem Item)
{
	if (!Wallet.Buy(Item)) { return false; }
	Save();
	return true;
}

bool UHordeProgress::Exchange(int32 Amount)
{
	if (!Wallet.Exchange(Amount)) { return false; }
	Save();
	return true;
}

const TArray<EHordeUpgrade>& UHordeProgress::BeginRun()
{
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
	if (LastReward > 0 || bSpend) { Save(); }
}

void UHordeProgress::ShowSample()
{
	bSaving = false;
	Wallet = FWallet();
	Wallet.Starlight = 1240;
	Wallet.Moonglass = 300;
	Wallet.VitalityBoons = 1;
}
