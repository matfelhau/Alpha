#include "HordeProgress.h"

#include "../HordeRoster.h"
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
	if (bSaveFailed) { Save(Progress); }
	Super::Deinitialize();
}

void UHordeProgress::Open(const FProgressStore& InStore)
{
	Store = InStore;
	Progress = Store->Read();
	bSaveFailed = false;
}

bool UHordeProgress::Save(const FProgress& Next)
{
	bSaveFailed = Store.IsSet() && !Store->Write(Next);
	return !bSaveFailed;
}

bool UHordeProgress::Commit(const FProgress& Next)
{
	if (!Save(Next)) { return false; }
	Progress = Next;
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

const TArray<EHordeUpgrade>& UHordeProgress::BeginRun()
{
	// En premie fra forrige runde kan vente paa aa bli lagret.
	if (bSaveFailed) { Save(Progress); }
	RunBoons = Progress.Wallet.GetBoons();
	return RunBoons;
}

void UHordeProgress::EndRun(float Seconds)
{
	LastReward = FWallet::GetReward(Seconds);
	Progress.Wallet.Earn(LastReward);
	if (LastReward > 0) { Progress.Summons.Welcome(); }
	const bool bSpend = Seconds >= ShopRules::BoonSeconds && RunBoons.Num() > 0;
	if (bSpend) { Progress.Wallet.SpendBoons(RunBoons); }
	RunBoons.Reset();
	if (LastReward > 0 || bSpend) { Save(Progress); }
}

void UHordeProgress::ShowSample()
{
	Store.Reset();
	bSaveFailed = false;
	Progress = FProgress();
	Progress.Wallet.Starlight = 1240;
	Progress.Wallet.Moonglass = 300;
	Progress.Wallet.VitalityBoons = 1;
	Progress.Wallet.Shards = 26;
}
