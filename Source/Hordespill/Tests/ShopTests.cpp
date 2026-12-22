#include "../Meny/MenyFlyt.h"
#include "../Shop/ProgressSaveGame.h"
#include "../Shop/WalletSim.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ShopTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	/** Egen fil, saa testene aldri roerer framgangen til spilleren. */
	const TCHAR* const Slot = TEXT("AutomationProgress");

	void Clean()
	{
		for (const FString& Name : { FString(Slot), UProgressSaveGame::GetBackup(Slot), UProgressSaveGame::GetUnreadable(Slot), UProgressSaveGame::GetNewer(Slot, 7) }) { UGameplayStatics::DeleteGameInSlot(Name, 0); }
	}

	void Break(const FString& Name)
	{
		TArray<uint8> Bytes;
		UGameplayStatics::LoadDataFromSlot(Bytes, Name, 0);
		Bytes.SetNum(Bytes.Num() / 2);
		UGameplayStatics::SaveDataToSlot(Bytes, Name, 0);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopBuyTest, "Hordespill.Shop.Kjoep", ShopTest::Flags)
bool FShopBuyTest::RunTest(const FString&)
{
	FWallet Wallet;
	TestFalse(TEXT("Uten Starlight kan ingenting kjoepes"), Wallet.Buy(EShopItem::BoonPower));
	Wallet.Earn(ShopRules::BoonPrice * 2 - 1);
	TestTrue(TEXT("Raad til en"), Wallet.Buy(EShopItem::BoonPower));
	TestFalse(TEXT("men ikke til to"), Wallet.Buy(EShopItem::BoonPower));
	TestEqual(TEXT("Prisen er trukket en gang"), Wallet.Starlight, ShopRules::BoonPrice - 1);
	TestEqual(TEXT("En boon"), Wallet.GetOwned(EShopItem::BoonPower), 1);
	Wallet.Earn(-500);
	TestEqual(TEXT("Man kan ikke tjene minus"), Wallet.Starlight, ShopRules::BoonPrice - 1);
	Wallet.Earn(100000);
	TestFalse(TEXT("En ukjent vare"), Wallet.Buy(EShopItem::Count));
	for (const FShopItem& Item : FWallet::GetItems())
	{
		TestTrue(TEXT("Alt koster noe"), Item.Price > 0);
		const int32 Before = Wallet.Starlight;
		TestEqual(TEXT("Bare det som kan brukes, selges"), Wallet.Buy(Item.Id), Item.bReady);
		TestEqual(TEXT("Ingen betaler for noe de ikke faar"), Wallet.Starlight, Before - (Item.bReady ? Item.Price : 0));
	}
	Wallet.Starlight = ShopRules::MaxAmount - 5;
	Wallet.Earn(MAX_int32);
	TestEqual(TEXT("Stopper paa det hoeyeste"), Wallet.Starlight, ShopRules::MaxAmount);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopExchangeTest, "Hordespill.Shop.Veksling", ShopTest::Flags)
bool FShopExchangeTest::RunTest(const FString&)
{
	FWallet Wallet;
	Wallet.Moonglass = 300;
	Wallet.Starlight = 20;
	TestFalse(TEXT("Ikke mer enn man har"), Wallet.Exchange(301));
	TestFalse(TEXT("Ikke null"), Wallet.Exchange(0));
	TestFalse(TEXT("Ikke tilbake til Moonglass"), Wallet.Exchange(-10));
	TestTrue(TEXT("Uendret etter nei"), Wallet.Moonglass == 300 && Wallet.Starlight == 20);
	TestTrue(TEXT("En til en"), Wallet.Exchange(200) && Wallet.Moonglass == 100 && Wallet.Starlight == 220);
	Wallet.Starlight = ShopRules::MaxAmount;
	TestFalse(TEXT("Ingen Moonglass forsvinner naar det er fullt"), Wallet.Exchange(100));
	TestEqual(TEXT("De er der fortsatt"), Wallet.Moonglass, 100);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopRunTest, "Hordespill.Shop.RundeOgBoon", ShopTest::Flags)
bool FShopRunTest::RunTest(const FString&)
{
	TestEqual(TEXT("Ti minutter gir 200"), FWallet::GetReward(600.f), 200);
	TestEqual(TEXT("Ingen runde gir ingenting"), FWallet::GetReward(0.f), 0);
	TestEqual(TEXT("Minus gir ingenting"), FWallet::GetReward(-9.f), 0);

	FWallet Wallet;
	Wallet.PowerBoons = 2;
	const TArray<EHordeUpgrade> Boons = Wallet.GetBoons();
	TestTrue(TEXT("Bare den man eier"), Boons.Num() == 1 && Boons[0] == EHordeUpgrade::Power);
	FUpgradeSim Sim;
	Sim.Reset(1);
	for (const EHordeUpgrade Boon : Boons) { TestTrue(TEXT("Kortet gis"), Sim.Grant(Boon)); }
	TestEqual(TEXT("Runden starter paa nivaa 1"), Sim.GetTaken(EHordeUpgrade::Power), 1);
	TestEqual(TEXT("og den virker"), Sim.GetFactors().Damage, 1.f + UpgradeRules::Power);
	TestFalse(TEXT("uten aa gi et valg"), Sim.IsChoosing());
	for (int32 Level = 1; Level < UpgradeRules::MaxLevel; ++Level) { Sim.Grant(EHordeUpgrade::Power); }
	TestFalse(TEXT("Ikke over hoeyeste nivaa"), Sim.Grant(EHordeUpgrade::Power));
	TestFalse(TEXT("Mend er ikke et nivaa"), Sim.Grant(EHordeUpgrade::Mend));
	Wallet.SpendBoons(Boons);
	TestEqual(TEXT("En runde bruker en"), Wallet.PowerBoons, 1);
	Wallet.SpendBoons({ EHordeUpgrade::Vitality });
	TestEqual(TEXT("Aldri under null"), Wallet.VitalityBoons, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopSaveTest, "Hordespill.Shop.Lagring", ShopTest::Flags)
bool FShopSaveTest::RunTest(const FString&)
{
	using namespace ShopTest;
	Clean();
	TestEqual(TEXT("Uten fil er lommeboken tom"), UProgressSaveGame::Read(Slot).Starlight, 0);

	FWallet Wallet;
	Wallet.Starlight = 1240;
	Wallet.Moonglass = 300;
	Wallet.Embers = 5;
	Wallet.Shards = 6;
	Wallet.PowerBoons = 7;
	Wallet.VitalityBoons = 8;
	TestTrue(TEXT("Lagres"), UProgressSaveGame::Write(Slot, Wallet));
	FWallet Read = UProgressSaveGame::Read(Slot);
	TestTrue(TEXT("Alt er likt etter en ny start"), Read.Starlight == 1240 && Read.Moonglass == 300 && Read.Embers == 5 && Read.Shards == 6 && Read.PowerBoons == 7 && Read.VitalityBoons == 8);

	AddExpectedMessage(TEXT("kan ikke leses"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 3);
	Break(Slot);
	TestEqual(TEXT("En halv fil gir kopien"), UProgressSaveGame::Read(Slot).Starlight, 1240);
	TestTrue(TEXT("og den halve er tatt vare paa"), UGameplayStatics::DoesSaveGameExist(UProgressSaveGame::GetUnreadable(Slot), 0));
	Break(UProgressSaveGame::GetBackup(Slot));
	TestEqual(TEXT("Er begge oedelagt, er lommeboken tom"), UProgressSaveGame::Read(Slot).Starlight, 0);

	Wallet.Starlight = -50;
	Wallet.Moonglass = MAX_int32;
	UProgressSaveGame::Write(Slot, Wallet);
	Read = UProgressSaveGame::Read(Slot);
	TestTrue(TEXT("Umulige tall holdes paa plass"), Read.Starlight == 0 && Read.Moonglass == ShopRules::MaxAmount);

	// Gaa tilbake.bat kan legge inn et eldre spill enn det som lagret sist.
	UProgressSaveGame::Write(Slot, Wallet, 7);
	UProgressSaveGame::Read(Slot);
	TestTrue(TEXT("Framgang fra en nyere utgave tas vare paa"), UGameplayStatics::DoesSaveGameExist(UProgressSaveGame::GetNewer(Slot, 7), 0));

	// Er filen oedelagt, er det kopien som er fra den nyere utgaven, og den som skal tas vare paa.
	TArray<uint8> Backup;
	UGameplayStatics::LoadDataFromSlot(Backup, UProgressSaveGame::GetBackup(Slot), 0);
	UGameplayStatics::DeleteGameInSlot(UProgressSaveGame::GetNewer(Slot, 7), 0);
	Break(Slot);
	UProgressSaveGame::Read(Slot);
	TArray<uint8> Kept;
	UGameplayStatics::LoadDataFromSlot(Kept, UProgressSaveGame::GetNewer(Slot, 7), 0);
	TestTrue(TEXT("Den hele kopien tas vare paa, ikke den oedelagte filen"), Backup.Num() > 0 && Kept == Backup);
	Clean();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopFlowTest, "Hordespill.Shop.Menyen", ShopTest::Flags)
bool FShopFlowTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	Flow.ShowShopTab(EMenybutikk::Moonglass);
	TestTrue(TEXT("Fanen finnes bare i shoppen"), Flow.GetShopTab() == EMenybutikk::Supplies);
	Flow.Confirm();
	Flow.Choose(EMenyvalg::Shop);
	TestTrue(TEXT("Aapnes fra hovedmenyen foer runden"), Flow.GetSide() == EMenyside::Shop && Flow.IsBeforeRun() && !Flow.IsHoldingRun());
	Flow.Move(-1);
	TestEqual(TEXT("Rundt til den siste varen"), Flow.GetMarked(), FWallet::GetItems().Num() - 1);
	Flow.MoveShopTab(1);
	TestTrue(TEXT("Moonglass har ingen varer aa markere"), Flow.GetShopTab() == EMenybutikk::Moonglass && Flow.GetMarked() == 0);
	Flow.Move(1);
	TestEqual(TEXT("Markeringen staar"), Flow.GetMarked(), 0);
	Flow.MoveShopTab(1);
	TestTrue(TEXT("Rundt til Supplies"), Flow.GetShopTab() == EMenybutikk::Supplies);
	Flow.ShowShopTab(EMenybutikk::Moonglass);
	TestTrue(TEXT("Play finnes ikke her"), Flow.Choose(EMenyvalg::Play) == EMenyhandling::None);
	Flow.Back();
	TestTrue(TEXT("Tilbake med Shop markert"), Flow.GetSide() == EMenyside::Main && FMenyFlyt::GetChoices(EMenyside::Main)[Flow.GetMarked()] == EMenyvalg::Shop);
	Flow.Choose(EMenyvalg::Shop);
	TestTrue(TEXT("Starter alltid paa Supplies"), Flow.GetShopTab() == EMenybutikk::Supplies);
	return true;
}

#endif
