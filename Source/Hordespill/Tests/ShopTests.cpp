#include "../Fiender/DangerSim.h"
#include "../Goals/GoalSim.h"
#include "../Meny/MenyFlyt.h"
#include "../Meny/MenyMelding.h"
#include "../Shop/HordeProgress.h"
#include "../Shop/ProgressSaveGame.h"
#include "../Shop/ShopFlyt.h"
#include "../Shop/WalletSim.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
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
		for (const FString& Name : { FString(Slot), UProgressSaveGame::GetBackup(Slot), UProgressSaveGame::GetUnreadable(Slot), UProgressSaveGame::GetUnreadable(UProgressSaveGame::GetBackup(Slot)), UProgressSaveGame::GetNewer(Slot, 7) }) { UGameplayStatics::DeleteGameInSlot(Name, 0); }
	}

	/** Filer i minnet. Refused er filen som ikke lar seg skrive. */
	class FBadDisk : public FProgressDisk
	{
	public:
		virtual bool Exists(const FString& Name) const override { return Files.Contains(Name); }
		virtual bool Load(TArray<uint8>& Bytes, const FString& Name) const override
		{
			const TArray<uint8>* Found = Files.Find(Name);
			if (!Found || Locked.Contains(Name)) { return false; }
			Bytes = *Found;
			return true;
		}
		virtual bool Save(const TArray<uint8>& Bytes, const FString& Name) override
		{
			if (Name == Refused) { return false; }
			Files.Add(Name, Bytes);
			return true;
		}

		TMap<FString, TArray<uint8>> Files;
		FString Refused;
		/** Filer som finnes, men ikke kan leses akkurat naa. */
		TSet<FString> Locked;
	};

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

	Wallet = FWallet();
	Wallet.Moonglass = 300;
	Wallet.Earn(70);
	TestTrue(TEXT("Det vekslede er ikke tjent"), Wallet.Exchange(100) && Wallet.Starlight == 170 && Wallet.GetEarned() == 70);
	TestTrue(TEXT("En boon bruker det vekslede foerst"), Wallet.Buy(EShopItem::BoonPower) && Wallet.Starlight == 130 && Wallet.GetEarned() == 70);
	TestTrue(TEXT("Shards bruker bare det tjente"), Wallet.Buy(EShopItem::Shard) && Wallet.Starlight == 70 && Wallet.GetEarned() == 10);
	TestTrue(TEXT("og kan ikke betales med veksling"), !Wallet.Buy(EShopItem::Shard) && Wallet.Starlight == 70 && Wallet.Shards == 1);
	TestTrue(TEXT("Boons kan bruke litt av begge"), Wallet.Buy(EShopItem::BoonPower) && Wallet.Buy(EShopItem::BoonPower) == false && Wallet.Starlight == 30 && Wallet.GetEarned() == 10);
	Wallet.Exchanged = 500;
	Wallet.Limit();
	TestEqual(TEXT("Umulige tall gir ikke tjent Starlight"), Wallet.GetEarned(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopRunTest, "Hordespill.Shop.RundeOgBoon", ShopTest::Flags)
bool FShopRunTest::RunTest(const FString&)
{
	TestEqual(TEXT("Ti minutter uten fare gir 150"), FWallet::GetReward(600.f), 150);
	TestEqual(TEXT("Med Danger Level gir de omtrent to trekk"), FWallet::GetReward(DangerRules::GetPaidSeconds(600.f)), 201);
	auto Pay = [](int32 Level, bool bClimbs, TArray<float> Steps)
	{
		FDangerSim Danger;
		Danger.SetStart(Level, bClimbs);
		Danger.Reset();
		for (const float Time : Steps) { Danger.Step(Time); }
		return FWallet::GetReward(Steps.Last() * Danger.GetAverageReward());
	};
	TestTrue(TEXT("Bildene endrer ikke premien"), Pay(1, true, { 120.f, 140.f }) == 36 && Pay(1, true, { 120.125f, 140.f }) == 36 && Pay(1, true, { 140.f }) == 36);
	TestTrue(TEXT("heller ikke fra et hoeyere nivaa"), Pay(3, true, { 120.f, 140.f }) == 50 && Pay(3, true, { 120.125f, 140.f }) == 50);
	TestTrue(TEXT("eller paa et laast"), Pay(2, false, { 120.f, 140.f }) == 42 && Pay(2, false, { 120.125f, 140.f }) == 42);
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
	FProgressStore Store{ FString(Slot) };
	TestEqual(TEXT("Uten fil er lommeboken tom"), Store.Read().Wallet.Starlight, 0);

	FWallet Wallet;
	Wallet.Starlight = 1240;
	Wallet.Moonglass = 300;
	Wallet.Embers = 5;
	Wallet.Shards = 6;
	Wallet.PowerBoons = 7;
	Wallet.VitalityBoons = 8;
	Wallet.Exchanged = 40;
	TestTrue(TEXT("Lagres"), Store.Write({ Wallet }));
	FWallet Read = Store.Read().Wallet;
	TestTrue(TEXT("Alt er likt etter en ny start"), Read.Starlight == 1240 && Read.Moonglass == 300 && Read.Embers == 5 && Read.Shards == 6 && Read.PowerBoons == 7 && Read.VitalityBoons == 8 && Read.GetEarned() == 1200);

	AddExpectedMessage(TEXT("kan ikke leses"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 3);
	AddExpectedMessage(TEXT("kan heller ikke leses"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Break(Slot);
	TestEqual(TEXT("En halv fil gir kopien"), Store.Read().Wallet.Starlight, 1240);
	TestTrue(TEXT("og den halve er tatt vare paa"), UGameplayStatics::DoesSaveGameExist(UProgressSaveGame::GetUnreadable(Slot), 0));
	Break(UProgressSaveGame::GetBackup(Slot));
	TestEqual(TEXT("Er begge oedelagt, er lommeboken tom"), Store.Read().Wallet.Starlight, 0);

	Wallet.Starlight = -50;
	Wallet.Moonglass = MAX_int32;
	Store.Write({ Wallet });
	Read = Store.Read().Wallet;
	TestTrue(TEXT("Umulige tall holdes paa plass"), Read.Starlight == 0 && Read.Moonglass == ShopRules::MaxAmount);

	// Gaa tilbake.bat kan legge inn et eldre spill enn det som lagret sist.
	Store.Write({ Wallet }, 7);
	Store.Read();
	TestTrue(TEXT("Framgang fra en nyere utgave tas vare paa"), UGameplayStatics::DoesSaveGameExist(UProgressSaveGame::GetNewer(Slot, 7), 0));

	// Er filen oedelagt, er det kopien som er fra den nyere utgaven, og den som skal tas vare paa.
	TArray<uint8> Backup;
	UGameplayStatics::LoadDataFromSlot(Backup, UProgressSaveGame::GetBackup(Slot), 0);
	UGameplayStatics::DeleteGameInSlot(UProgressSaveGame::GetNewer(Slot, 7), 0);
	Break(Slot);
	Store.Read();
	TArray<uint8> Kept;
	UGameplayStatics::LoadDataFromSlot(Kept, UProgressSaveGame::GetNewer(Slot, 7), 0);
	TestTrue(TEXT("Den hele kopien tas vare paa, ikke den oedelagte filen"), Backup.Num() > 0 && Kept == Backup);
	Clean();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopFailedCopyTest, "Hordespill.Shop.NyereFilSkrivesAldriOver", ShopTest::Flags)
bool FShopFailedCopyTest::RunTest(const FString&)
{
	using namespace ShopTest;
	const TSharedRef<FBadDisk> Disk = MakeShared<FBadDisk>();
	const FString Main(Slot);
	const FString Newer = UProgressSaveGame::GetNewer(Main, 7);
	FWallet Wallet;
	Wallet.Starlight = 500;
	FProgressStore(Main, Disk).Write({ Wallet }, 7);
	const TArray<uint8> Original = Disk->Files[Main];

	AddExpectedMessage(TEXT("ikke tatt vare paa"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Disk->Refused = Newer;
	FProgressStore Store(Main, Disk);
	TestEqual(TEXT("Den nyere filen kan leses"), Store.Read().Wallet.Starlight, 500);
	Wallet.Starlight = 600;
	TestFalse(TEXT("Uten kopi skrives ingenting"), Store.Write({ Wallet }));
	TestTrue(TEXT("Originalen og reserven er uroert"), Disk->Files[Main] == Original && Disk->Files[UProgressSaveGame::GetBackup(Main)] == Original);
	Disk->Refused.Reset();
	TestTrue(TEXT("Naar kopien gaar, lagres det igjen"), Store.Write({ Wallet }));
	TestTrue(TEXT("og originalen er tatt vare paa"), Disk->Files[Newer] == Original);
	TestEqual(TEXT("Den nye saldoen gjelder"), FProgressStore(Main, Disk).Read().Wallet.Starlight, 600);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopLockedCopyTest, "Hordespill.Shop.LaastKopiSkrivesAldriOver", ShopTest::Flags)
bool FShopLockedCopyTest::RunTest(const FString&)
{
	using namespace ShopTest;
	const TSharedRef<FBadDisk> Disk = MakeShared<FBadDisk>();
	const FString Main(Slot);
	const FString Backup = UProgressSaveGame::GetBackup(Main);
	FWallet Wallet;
	Wallet.Starlight = 500;
	FProgressStore(Main, Disk).Write({ Wallet });
	const TArray<uint8> Original = Disk->Files[Backup];

	AddExpectedMessage(TEXT("kan heller ikke leses"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	AddExpectedMessage(TEXT("ikke tatt vare paa"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Disk->Files.Remove(Main);
	Disk->Locked.Add(Backup);
	FProgressStore Store(Main, Disk);
	TestEqual(TEXT("Uten hovedfil og med laast kopi er alt tomt"), Store.Read().Wallet.Starlight, 0);
	Wallet.Starlight = 20;
	TestFalse(TEXT("Ingenting skrives mens kopien er laast"), Store.Write({ Wallet }));
	TestTrue(TEXT("og kopien er uroert"), Disk->Files[Backup] == Original && !Disk->Files.Contains(Main));
	Disk->Locked.Reset();
	TestTrue(TEXT("Naar disken svarer igjen, lagres det"), Store.Write({ Wallet }));
	const FString Kept = UProgressSaveGame::GetUnreadable(Backup);
	TestTrue(TEXT("Den gamle framgangen er tatt vare paa"), Disk->Files.Contains(Kept) && Disk->Files[Kept] == Original);
	TestEqual(TEXT("og kan hentes tilbake"), FProgressStore(Kept, Disk).Read().Wallet.Starlight, 500);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopFailedSaveTest, "Hordespill.Shop.LagringSomFeiler", ShopTest::Flags)
bool FShopFailedSaveTest::RunTest(const FString&)
{
	using namespace ShopTest;
	const TSharedRef<FBadDisk> Disk = MakeShared<FBadDisk>();
	const FString Main(Slot);
	FWallet Start;
	Start.Starlight = 100;
	Start.Moonglass = 50;
	FProgressStore(Main, Disk).Write({ Start });
	UHordeProgress* Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	Progress->Open(FProgressStore(Main, Disk));
	auto OnDisk = [&Disk, &Main] { return FProgressStore(Main, Disk).Read().Wallet; };

	AddExpectedMessage(TEXT("kunne ikke lagres"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 3);
	Disk->Refused = Main;
	TestFalse(TEXT("Et kjoep som ikke lagres, gjelder ikke"), Progress->Buy(EShopItem::BoonPower));
	TestFalse(TEXT("heller ikke en veksling"), Progress->Exchange(50));
	TestTrue(TEXT("Ingenting er trukket"), Progress->GetWallet().Starlight == 100 && Progress->GetWallet().Moonglass == 50 && Progress->GetWallet().PowerBoons == 0);
	TestTrue(TEXT("Spilleren faar vite det"), Progress->HasSaveFailed());
	FRunRecord Run;
	Run.Seconds = 600.f;
	Progress->EndRun(Run);
	TestTrue(TEXT("Premien beholdes til den kan lagres"), Progress->GetWallet().Starlight == 250 && Progress->HasSaveFailed() && OnDisk().Starlight == 100);

	Disk->Refused.Reset();
	TestTrue(TEXT("Neste forsoek gaar"), Progress->Buy(EShopItem::BoonPower));
	TestFalse(TEXT("og beskjeden er borte"), Progress->HasSaveFailed());
	const FWallet Saved = OnDisk();
	TestTrue(TEXT("Premien er med, og kjoepet er trukket en gang"), Saved.Starlight == 250 - ShopRules::BoonPrice && Saved.PowerBoons == 1 && Saved.Moonglass == 50);
	TestEqual(TEXT("Det samme vises"), Progress->GetWallet().Starlight, Saved.Starlight);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopRunBonusTest, "Hordespill.Shop.Oppdragene", ShopTest::Flags)
bool FShopRunBonusTest::RunTest(const FString&)
{
	UHordeProgress* Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	Progress->BeginRun();
	Progress->AddRunBonus(8);
	Progress->AddRunBonus(10);
	Progress->AddRunBonus(-5);
	TestEqual(TEXT("Oppdragene i runden kan vises foer den er over"), Progress->GetRunBonus(), 18);
	TestEqual(TEXT("Ingenting utbetales midt i runden"), Progress->GetWallet().Starlight, 0);
	FRunRecord Run;
	Run.Seconds = 600.f;
	const int32 Reward = FWallet::GetReward(Run.Seconds);
	Progress->EndRun(Run);
	TestTrue(TEXT("Tiden og oppdragene vises hver for seg"), Progress->GetLastReward() == Reward && Progress->GetLastBonus() == 18);
	TestEqual(TEXT("Summen stemmer med saldoen"), Progress->GetWallet().Starlight, Reward + 18);

	Progress->BeginRun();
	Progress->EndRun(Run);
	TestTrue(TEXT("Oppdragene betales bare en gang"), Progress->GetLastBonus() == 0 && Progress->GetWallet().Starlight == 2 * Reward + 18);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDangerPayTest, "Hordespill.Shop.FarligereRunderGirMer", ShopTest::Flags)
bool FDangerPayTest::RunTest(const FString&)
{
	using namespace ShopTest;
	UHordeProgress* Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	Progress->Open(FProgressStore(FString(Slot), MakeShared<FBadDisk>()));
	FRunRecord Run;
	Run.Seconds = 600.f;
	Progress->EndRun(Run, 1.5f);
	TestEqual(TEXT("Halvannen gang saa mye"), Progress->GetLastReward(), 225);
	Progress->EndRun(Run);
	TestEqual(TEXT("Uten fare som foer"), Progress->GetLastReward(), 150);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGoalPaidOnceTest, "Hordespill.Maal.BetalesEnGang", ShopTest::Flags)
bool FGoalPaidOnceTest::RunTest(const FString&)
{
	using namespace ShopTest;
	const FName Goal(TEXT("Runs1"));
	const TSharedRef<FBadDisk> Disk = MakeShared<FBadDisk>();
	const FString Main(Slot);
	FWallet Start;
	Start.Starlight = 100;
	FProgressStore(Main, Disk).Write({ Start });
	auto Open = [&Disk, &Main]
	{
		UHordeProgress* Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
		Progress->Open(FProgressStore(Main, Disk));
		return Progress;
	};

	AddExpectedMessage(TEXT("kunne ikke lagres"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	UHordeProgress* First = Open();
	Disk->Refused = Main;
	TestFalse(TEXT("Kan det ikke lagres, betales ingenting"), First->GrantGoal(Goal, 50));
	TestTrue(TEXT("og det finnes ingen kvittering"), First->GetWallet().Starlight == 100 && First->GetPaidGoals().Num() == 0);
	Disk->Refused.Reset();
	TestTrue(TEXT("Neste forsoek gaar"), First->GrantGoal(Goal, 50));

	// Spillet stopper her, foer maalet er krysset av i Home.json.
	UHordeProgress* Second = Open();
	TestTrue(TEXT("Starlight og kvitteringen ligger i samme fil"), Second->GetWallet().Starlight == 150 && Second->GetPaidGoals().Contains(Goal));
	FGoalBook Book;
	TestTrue(TEXT("Krysset settes fra kvitteringen"), GoalRules::Settle(Second->GetPaidGoals(), Book) && Book.Claimed.Contains(Goal));
	TestFalse(TEXT("bare en gang"), GoalRules::Settle(Second->GetPaidGoals(), Book));
	TestTrue(TEXT("Samme maal en gang til"), Second->GrantGoal(Goal, 50));
	TestEqual(TEXT("gir ikke mer"), Second->GetWallet().Starlight, 150);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTalentStoreTest, "Hordespill.Talents.KjoepetLagres", ShopTest::Flags)
bool FTalentStoreTest::RunTest(const FString&)
{
	using namespace ShopTest;
	const FName Aurora(TEXT("aurora"));
	const TSharedRef<FBadDisk> Disk = MakeShared<FBadDisk>();
	const FString Main(Slot);
	FWallet Start;
	Start.Starlight = 100;
	FProgressStore(Main, Disk).Write({ Start });
	UHordeProgress* Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	Progress->Open(FProgressStore(Main, Disk));
	TestFalse(TEXT("Uten Embers gaar det ikke"), Progress->UpgradeTalent(Aurora, 1));
	TestTrue(TEXT("Embers kjoepes i shoppen"), Progress->Buy(EShopItem::Embers));

	AddExpectedMessage(TEXT("kunne ikke lagres"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Disk->Refused = Main;
	TestFalse(TEXT("Et kjoep som ikke lagres, gjelder ikke"), Progress->UpgradeTalent(Aurora, 1));
	TestTrue(TEXT("og ingenting er trukket"), Progress->GetWallet().Embers == ShopRules::EmbersAmount && Progress->GetTalents().GetLevel(Aurora, 1) == 1);
	Disk->Refused.Reset();
	TestTrue(TEXT("Kjoept"), Progress->UpgradeTalent(Aurora, 1));
	TestFalse(TEXT("En figur som ikke er ferdig, kan ikke oppgraderes"), Progress->UpgradeTalent(TEXT("isolde"), 0));

	const FProgress Read = FProgressStore(Main, Disk).Read();
	TestEqual(TEXT("Nivaaet er der etter en ny start"), Read.Talents.GetLevel(Aurora, 1), 2);
	TestEqual(TEXT("De andre er uroert"), Read.Talents.GetLevel(Aurora, 0), 1);
	TestEqual(TEXT("Prisen er trukket en gang"), Read.Wallet.Embers, ShopRules::EmbersAmount - TalentRules::GetPrice(1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopFlowTest, "Hordespill.Shop.Siden", ShopTest::Flags)
bool FShopFlowTest::RunTest(const FString&)
{
	FShopFlyt Flow;
	Flow.Move(-1);
	TestEqual(TEXT("Rundt til den siste varen"), Flow.GetMarked(), FWallet::GetItems().Num() - 1);
	Flow.Mark(FWallet::GetItems().Num());
	TestEqual(TEXT("En vare som ikke finnes, kan ikke markeres"), Flow.GetMarked(), FWallet::GetItems().Num() - 1);
	Flow.MoveTab(1);
	Flow.Move(1);
	TestTrue(TEXT("Uten vaapen er det ingenting aa markere"), Flow.GetTab() == EShopTab::Weapons && Flow.GetMarked() == 0);
	Flow.SetNumWeapons(3);
	Flow.Turn(30.f);
	Flow.Mark(0);
	TestEqual(TEXT("Vaapenet er dreid"), Flow.GetYaw(), 30.f);
	Flow.Move(-1);
	TestTrue(TEXT("Rundt til det siste vaapenet, sett forfra"), Flow.GetMarked() == 2 && Flow.GetYaw() == 0.f);
	Flow.MoveTab(1);
	Flow.Move(1);
	TestTrue(TEXT("Moonglass har ingen varer aa markere"), Flow.GetTab() == EShopTab::Moonglass && Flow.GetMarked() == 0);
	Flow.MoveTab(1);
	TestTrue(TEXT("Rundt til Supplies"), Flow.GetTab() == EShopTab::Supplies);

	Flow.MoveExchange(-1, 300);
	TestEqual(TEXT("Aldri under null"), Flow.GetExchange(300), 0);
	Flow.SetExchangePercent(67, 300);
	TestEqual(TEXT("Hele steg"), Flow.GetExchange(300), 200);
	Flow.SetExchangePercent(100, 305);
	TestEqual(TEXT("Helt til hoeyre er alt"), Flow.GetExchange(305), 305);
	Flow.MoveExchange(1, 305);
	TestEqual(TEXT("Aldri mer enn spilleren har"), Flow.GetExchange(305), 305);
	TestEqual(TEXT("heller ikke naar noe er brukt i mellomtiden"), Flow.GetExchange(5), 5);
	Flow.MoveExchange(-1, 5);
	TestEqual(TEXT("Et steg ned regnes fra det som vises"), Flow.GetExchange(305), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopMenuTest, "Hordespill.Shop.Menyen", ShopTest::Flags)
bool FShopMenuTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	Flow.Confirm();
	const TArray<EMenyvalg> Choices = FMenyFlyt::GetChoices(EMenyside::Main);
	const EMenyvalg* Choice = Choices.FindByPredicate([](EMenyvalg Each) { const FMenySide* Page = MenyMelding::FindSide(Each); return Page && Page->Id == TEXT("shop"); });
	if (!TestNotNull(TEXT("Shop staar i hovedmenyen"), Choice)) { return false; }
	const EMenyvalg Shop = *Choice;
	Flow.Choose(Shop);
	const FMenySide* Page = MenyMelding::FindSide(Flow.GetSide());
	TestTrue(TEXT("Aapnes fra hovedmenyen foer runden"), Page && Page->Id == TEXT("shop") && Flow.IsBeforeRun() && !Flow.IsHoldingRun());
	TestTrue(TEXT("Play finnes ikke her"), Flow.Choose(EMenyvalg::Play) == EMenyhandling::None);
	Flow.Back();
	TestTrue(TEXT("Tilbake med Shop markert"), Flow.GetSide() == EMenyside::Main && Choices[Flow.GetMarked()] == Shop);
	return true;
}

#endif
