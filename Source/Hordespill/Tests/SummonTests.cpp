#include "../HordeRoster.h"
#include "../Shop/HordeProgress.h"
#include "../Summon/SummonFlyt.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SummonTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FName Lyric(TEXT("lyric"));
	const FName Signature(TEXT("heartbreaker"));
	const FName Four(TEXT("dawnless"));
	const FName Juniper(TEXT("juniper"));

	FSummonPool MakePool()
	{
		FSummonPool Pool;
		Pool.Characters = { Lyric, Juniper };
		Pool.Signatures = { Signature, FName(TEXT("first-light")) };
		Pool.FourStars = { Four, FName(TEXT("wayside")) };
		return Pool;
	}

	struct FCount
	{
		int32 Five = 0;
		int32 Four = 0;
		int32 LongestWithoutFive = 0;
		int32 LongestWithoutFour = 0;
	};

	FCount Count(ESummonBanner Banner, int32 Pulls)
	{
		const FSummonPool Pool = MakePool();
		FSummonBook Book;
		FRandomStream Random(20261222);
		FCount Result;
		int32 WithoutFive = 0;
		int32 WithoutFour = 0;
		for (int32 Pull = 0; Pull < Pulls; ++Pull)
		{
			FWallet Wallet;
			Wallet.Starlight = SummonRules::Price;
			const int32 Stars = Book.Summon(Wallet, Pool, Banner, 1, Random)[0].Stars;
			Result.Five += Stars == 5 ? 1 : 0;
			Result.Four += Stars == 4 ? 1 : 0;
			WithoutFive = Stars == 5 ? 0 : WithoutFive + 1;
			WithoutFour = Stars >= 4 ? 0 : WithoutFour + 1;
			Result.LongestWithoutFive = FMath::Max(Result.LongestWithoutFive, WithoutFive);
			Result.LongestWithoutFour = FMath::Max(Result.LongestWithoutFour, WithoutFour);
		}
		return Result;
	}

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSummonOddsTest, "Hordespill.Summon.SjanserOgGarantier", SummonTest::Flags)
bool FSummonOddsTest::RunTest(const FString&)
{
	using namespace SummonTest;
	constexpr int32 Pulls = 200000;
	const FCount Characters = Count(ESummonBanner::Characters, Pulls);
	TestEqual(TEXT("Karakterer: trekk per 5 stjerner"), Pulls / static_cast<float>(Characters.Five), SummonRules::GetAverage(0.03f, 40), 0.7f);
	TestEqual(TEXT("Karakterer: aldri 40 uten"), Characters.LongestWithoutFive, 39);
	TestEqual(TEXT("Karakterer: aldri 10 uten 4 eller bedre"), Characters.LongestWithoutFour, 9);
	TestTrue(TEXT("Karakterer: garantien gir minst sjansen som er oppgitt"), Characters.Four >= Pulls * 0.12f);

	const FCount Weapons = Count(ESummonBanner::Weapons, Pulls);
	TestEqual(TEXT("Vaapen: trekk per 5 stjerner"), Pulls / static_cast<float>(Weapons.Five), SummonRules::GetAverage(0.04f, 30), 0.5f);
	TestEqual(TEXT("Vaapen: aldri 30 uten"), Weapons.LongestWithoutFive, 29);
	TestEqual(TEXT("Vaapen: aldri 10 uten 4 eller bedre"), Weapons.LongestWithoutFour, 9);
	TestTrue(TEXT("Vaapen: garantien gir minst sjansen som er oppgitt"), Weapons.Four >= Pulls * 0.16f);

	// Sjansen paa et vanlig trekk, uten hjelp fra garantiene.
	const FSummonPool Pool = MakePool();
	FRandomStream Random(7);
	int32 Five = 0;
	int32 AtLeastFour = 0;
	for (int32 Pull = 0; Pull < Pulls; ++Pull)
	{
		FSummonBook Fresh;
		FWallet Wallet;
		Wallet.Starlight = SummonRules::Price;
		const int32 Stars = Fresh.Summon(Wallet, Pool, ESummonBanner::Characters, 1, Random)[0].Stars;
		Five += Stars == 5 ? 1 : 0;
		AtLeastFour += Stars >= 4 ? 1 : 0;
	}
	TestEqual(TEXT("3 %"), Five / static_cast<float>(Pulls), 0.03f, 0.002f);
	TestEqual(TEXT("3 og 12 %"), AtLeastFour / static_cast<float>(Pulls), 0.15f, 0.004f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSummonPayTest, "Hordespill.Summon.Betaling", SummonTest::Flags)
bool FSummonPayTest::RunTest(const FString&)
{
	using namespace SummonTest;
	const FSummonPool Pool = MakePool();
	FRandomStream Random(1);
	FSummonBook Book;
	FWallet Wallet;
	Wallet.Starlight = 99;
	Wallet.Moonglass = 5000;
	TestEqual(TEXT("For lite Starlight gir ingenting"), Book.Summon(Wallet, Pool, ESummonBanner::Characters, 1, Random).Num(), 0);
	TestTrue(TEXT("og Moonglass brukes aldri"), Wallet.Starlight == 99 && Wallet.Moonglass == 5000 && Book.CharactersWithoutFive == 0);
	Wallet.Starlight = 1000;
	TestEqual(TEXT("Bare ett eller ti"), Book.Summon(Wallet, Pool, ESummonBanner::Characters, 3, Random).Num(), 0);
	TestEqual(TEXT("En tom liste kan ikke trekkes fra"), Book.Summon(Wallet, FSummonPool(), ESummonBanner::Characters, 1, Random).Num(), 0);
	TestEqual(TEXT("Ingenting er betalt"), Wallet.Starlight, 1000);
	TestEqual(TEXT("Ti trekk"), Book.Summon(Wallet, Pool, ESummonBanner::Characters, 10, Random).Num(), 10);
	TestEqual(TEXT("koster 1000"), Wallet.Starlight, 0);

	FWallet Mixed;
	FSummonBook Fresh;
	Mixed.Moonglass = 5000;
	Mixed.Earn(90);
	TestTrue(TEXT("Veksler til Starlight"), Mixed.Exchange(3000));
	TestEqual(TEXT("Vekslet Starlight kjoeper ikke trekk"), Fresh.Summon(Mixed, Pool, ESummonBanner::Characters, 1, Random).Num(), 0);
	TestEqual(TEXT("og teller ikke i Saving For"), Fresh.GetSaving(Mixed, Pool).Starlight, 90);
	Mixed.Earn(10);
	TestEqual(TEXT("Med nok tjent gaar det"), Fresh.Summon(Mixed, Pool, ESummonBanner::Characters, 1, Random).Num(), 1);
	TestTrue(TEXT("Bare det tjente er brukt"), Mixed.Starlight == 3000 && Mixed.GetEarned() == 0);

	FSummonBook Story;
	FWallet Gifted;
	FSummonResult Gift;
	TestTrue(TEXT("En figur kan gis"), Story.Give(Gifted, Juniper, Gift) && Gift.bNew && Gift.Id == Juniper && Story.Characters.FindOrAdd(Juniper) == 1);
	TestFalse(TEXT("men bare en gang"), Story.Give(Gifted, Juniper, Gift));
	TestTrue(TEXT("Det er ikke et trekk"), Story.Pulls == 0 && Story.History.Num() == 0 && Story.CharactersWithoutFive == 0);
	Story.Characters.Add(Lyric, 1);
	TestTrue(TEXT("Har man henne, blir det en kopi"), Story.Give(Gifted, Lyric, Gift) && !Gift.bNew && Gift.Shards == 0 && Story.Characters.FindOrAdd(Lyric) == 2);
	FSummonBook Full;
	Full.Characters.Add(Lyric, SummonRules::MaxCopies);
	TestTrue(TEXT("Har man alle, blir det Shards"), Full.Give(Gifted, Lyric, Gift) && Gift.Shards == SummonRules::ShardsForSpareFive && Gifted.Shards == SummonRules::ShardsForSpareFive);

	TestTrue(TEXT("Gaven kommer etter foerste runde"), Book.Welcome());
	TestFalse(TEXT("og bare en gang"), Book.Welcome());
	TestEqual(TEXT("Gjelder ikke vaapen"), Book.GetPrice(ESummonBanner::Weapons, 10), 1000);
	Book.Summon(Wallet, Pool, ESummonBanner::Characters, 1, Random);
	TestEqual(TEXT("Ett gratis er brukt"), Book.FreePulls, 9);
	TestEqual(TEXT("Ti til koster ett trekk"), Book.GetPrice(ESummonBanner::Characters, 10), 100);
	Wallet.Starlight = 100;
	TestEqual(TEXT("De siste gratis og ett betalt"), Book.Summon(Wallet, Pool, ESummonBanner::Characters, 10, Random).Num(), 10);
	TestTrue(TEXT("Alt er brukt"), Wallet.Starlight == 0 && Book.FreePulls == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSummonPrizeTest, "Hordespill.Summon.Premier", SummonTest::Flags)
bool FSummonPrizeTest::RunTest(const FString&)
{
	using namespace SummonTest;
	const FSummonPool Pool = MakePool();
	FRandomStream Random(3);
	FSummonBook Book;
	FWallet Wallet;
	Wallet.Starlight = 100000;
	int32 Shards = 0;
	int32 Boons = 0;
	TMap<FName, int32> Drawn;
	for (int32 Round = 0; Round < 100; ++Round)
	{
		for (const FSummonResult& Result : Book.Summon(Wallet, Pool, ESummonBanner::Weapons, 10, Random))
		{
			Shards += Result.Shards;
			Boons += Result.Prize == ESummonPrize::Boon ? 1 : 0;
			if (Result.Prize == ESummonPrize::Weapon) { TestEqual(TEXT("Ny bare foerste gang"), Result.bNew, Drawn.FindOrAdd(Result.Id)++ == 0); }
			if (Result.Stars == 5) { TestEqual(TEXT("5 stjerner er vaapenet man gaar for"), Result.Id, Signature); }
			TestTrue(TEXT("En kopi for mye blir Shards"), Result.Prize != ESummonPrize::Weapon || (Result.Shards > 0) == (Drawn[Result.Id] > SummonRules::MaxCopies));
		}
	}
	TestTrue(TEXT("Bare de siste trekkene huskes, og alle telles"), Book.History.Num() == SummonRules::MaxHistory && Book.Pulls == 1000);
	TestTrue(TEXT("Lommeboken faar alt"), Shards > 0 && Wallet.Shards == Shards && Boons > 0 && Wallet.PowerBoons + Wallet.VitalityBoons == Boons);
	TestEqual(TEXT("Hoeyst fire av hver"), Book.Weapons[Signature], SummonRules::MaxCopies);
	TestEqual(TEXT("Garantien for karakterer er sin egen"), Book.GetPullsToFive(ESummonBanner::Characters), 40);

	FSummonBook Fresh;
	Wallet.Shards = 39;
	TestFalse(TEXT("5 stjerner kan ikke kjoepes"), Fresh.BuyFourStar(Wallet, Pool, Signature));
	TestTrue(TEXT("20 Shards gir et valgt vaapen"), Fresh.BuyFourStar(Wallet, Pool, Four) && Fresh.Weapons[Four] == 1 && Wallet.Shards == 19);
	Wallet.Shards = 45;
	TestFalse(TEXT("Et vaapen man har, kjoepes ikke en gang til"), Fresh.BuyFourStar(Wallet, Pool, Four));
	TestFalse(TEXT("Temper krever at man har vaapenet"), Fresh.Temper(Wallet, Signature));
	TestTrue(TEXT("Foerste steg"), Fresh.GetTemper(Four) == 0 && Fresh.Temper(Wallet, Four) && Fresh.GetTemper(Four) == 1 && Wallet.Shards == 35);
	Fresh.Temper(Wallet, Four);
	TestTrue(TEXT("Tredje steg er det siste"), Fresh.Temper(Wallet, Four) && !Fresh.Temper(Wallet, Four) && Fresh.GetTemper(Four) == 3 && Wallet.Shards == 15);
	TestEqual(TEXT("Hvert steg gir like mye"), FSummonBook::GetTemperDamage(3), 1.f + 3.f * SummonRules::TemperDamage);
	Fresh.Weapons.Add(Signature, 1);
	Wallet.Shards = 9;
	TestFalse(TEXT("For faa Shards"), Fresh.Temper(Wallet, Signature));

	Wallet.Starlight = 700;
	FSummonSaving Saving = Fresh.GetSaving(Wallet, Pool);
	TestTrue(TEXT("Sparer til karakteren, helt til garantien"), Saving.Target == Fresh.GetTarget(Pool, ESummonBanner::Characters) && Saving.Goal == 4000 && Saving.Runs == 17);
	Fresh.SetTarget(Pool, ESummonBanner::Weapons, Signature);
	Wallet.Starlight = 3000;
	Saving = Fresh.GetSaving(Wallet, Pool);
	TestTrue(TEXT("Det sist valgte er det man sparer til"), Saving.Target == Signature && Saving.Goal == 3000 && Saving.Runs == 0);

	Fresh.CharactersWithoutFive = 4000;
	Fresh.WeaponsWithoutFour = -3;
	Fresh.FreePulls = 999;
	Fresh.Characters.Add(Lyric, 90);
	Fresh.Weapons.Add(Signature, -1);
	Fresh.Limit();
	TestTrue(TEXT("Umulige tall rettes"), Fresh.GetPullsToFive(ESummonBanner::Characters) == 1 && Fresh.WeaponsWithoutFour == 0 && Fresh.FreePulls == 10);
	TestTrue(TEXT("ogsaa antallene"), Fresh.Characters[Lyric] == SummonRules::MaxCopies && !Fresh.Weapons.Contains(Signature));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSummonTargetTest, "Hordespill.Summon.Valget", SummonTest::Flags)
bool FSummonTargetTest::RunTest(const FString&)
{
	using namespace SummonTest;
	const FSummonPool Pool = MakePool();
	FSummonBook Book;
	TestEqual(TEXT("Uten valg er det den foerste"), Book.GetTarget(Pool, ESummonBanner::Characters), Lyric);
	TestFalse(TEXT("Et 4-stjerners vaapen kan ikke velges"), Book.SetTarget(Pool, ESummonBanner::Weapons, Four));
	TestTrue(TEXT("Juniper kan velges"), Book.SetTarget(Pool, ESummonBanner::Characters, Juniper));
	Book.CharactersWithoutFive = SummonRules::CharacterFiveBy - 1;
	Book.CharactersWithoutFour = 4;
	TestEqual(TEXT("4 eller bedre kommer senest med den med 5"), Book.GetPullsToFour(ESummonBanner::Characters), 1);
	TestTrue(TEXT("Garantien staar naar valget byttes"), Book.SetTarget(Pool, ESummonBanner::Characters, Lyric) && Book.GetPullsToFive(ESummonBanner::Characters) == 1);
	Book.SetTarget(Pool, ESummonBanner::Characters, Juniper);
	FWallet Wallet;
	Wallet.Starlight = SummonRules::Price;
	FRandomStream Random(5);
	const TArray<FSummonResult> Results = Book.Summon(Wallet, Pool, ESummonBanner::Characters, 1, Random);
	TestTrue(TEXT("Garantien gir den man gaar for"), Results.Num() == 1 && Results[0].Id == Juniper && Results[0].bNew);
	TestEqual(TEXT("og begynner paa nytt"), Book.GetPullsToFive(ESummonBanner::Characters), SummonRules::CharacterFiveBy);
	Book.ChosenCharacter = FName(TEXT("borte"));
	TestEqual(TEXT("Et valg som ikke finnes lenger, blir den foerste"), Book.GetTarget(Pool, ESummonBanner::Characters), Lyric);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSummonPoolTest, "Hordespill.Summon.Utvalg", SummonTest::Flags)
bool FSummonPoolTest::RunTest(const FString&)
{
	const UHordeRoster& Roster = UHordeRoster::Get();
	const FSummonPool Pool = FSummonPool::FromRoster(Roster);
	TestFalse(TEXT("Startfiguren trekkes ikke"), Pool.Characters.Contains(Roster.GetCharacters()[0].Id));
	for (const FName& Id : Pool.Characters)
	{
		const FHordeCharacter* Character = Roster.Find(Id);
		TestTrue(TEXT("Bare ferdige figurer"), Character && Character->bReady && !Character->bUndecided);
	}
	for (const FName& Id : Pool.FourStars) { TestEqual(TEXT("4 stjerner"), Roster.FindWeapon(Id)->Rarity, 4); }
	TestTrue(TEXT("Begge kan trekkes fra"), Pool.Characters.Num() > 0 && Pool.CanDraw(ESummonBanner::Characters, Pool.Characters[0]) && Pool.Signatures.Num() > 0 && Pool.CanDraw(ESummonBanner::Weapons, Pool.Signatures[0]));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSummonFlowTest, "Hordespill.Summon.Visningen", SummonTest::Flags)
bool FSummonFlowTest::RunTest(const FString&)
{
	using namespace SummonTest;
	FSummonFlyt Flow;
	Flow.Toggle(ESummonPanel::Details);
	Flow.MoveBanner();
	TestTrue(TEXT("Fanen staar mens et panel er oppe"), Flow.GetBanner() == ESummonBanner::Characters);
	Flow.Toggle(ESummonPanel::Details);
	TestTrue(TEXT("Samme tast lukker"), Flow.GetPanel() == ESummonPanel::None);

	TArray<FSummonResult> Results;
	Results.SetNum(10);
	Results[2].Stars = 4;
	Results[5].Stars = 5;
	Results[5].Id = Lyric;
	Results[8].Stars = 5;
	Results[8].Id = Lyric;
	Flow.Start(Results);
	TestTrue(TEXT("Lyset kommer foerst og roeper ikke noe med en gang"), Flow.IsAtGate() && Flow.GetGateStars() == 3 && Flow.GetFocus() == INDEX_NONE);
	Flow.Next();
	TestTrue(TEXT("Et trykk hopper ikke over lyset"), Flow.IsAtGate() && Flow.GetShown() == 0);
	Flow.Tick(FSummonFlyt::GateSeconds * 0.9f);
	TestEqual(TEXT("Lyset blir gull"), Flow.GetGateStars(), 5);
	Flow.SkipGate();
	for (int32 Step = 0; Step < 200; ++Step) { Flow.Tick(0.1f); }
	TestTrue(TEXT("Stopper paa den med 5"), Flow.GetShown() == 6 && Flow.GetFocus() == 5);
	TestTrue(TEXT("Lyden faar det beste som er snudd, bare en gang"), Flow.TakeNewStars() == 5 && Flow.TakeNewStars() == 0);
	Flow.Next();
	TestTrue(TEXT("Neste gaar til den neste med 5"), Flow.GetShown() == 9 && Flow.GetFocus() == 8);
	Flow.Skip();
	TestTrue(TEXT("Hopp viser resten, og den siste med 5 blir staaende"), Flow.GetShown() == 10 && Flow.GetFocus() == 8 && Flow.IsRevealing());
	TestEqual(TEXT("Kort som hoppes over, hoeres ogsaa"), Flow.TakeNewStars(), 5);
	Flow.Next();
	TestFalse(TEXT("og saa tilbake til siden"), Flow.IsRevealing());

	Results.SetNum(1);
	Flow.Start(Results);
	Flow.Tick(FSummonFlyt::GateSeconds);
	Flow.Tick(0.1f);
	TestTrue(TEXT("Uten noe bedre er lyset blaatt"), Flow.GetGateStars() == 3 && Flow.GetShown() == 1);
	TestEqual(TEXT("og uten egen lyd"), Flow.TakeNewStars(), 3);

	FSummonBook Book;
	Book.Characters.Add(Lyric, 3);
	Results.SetNum(3);
	Results[0].Id = Results[2].Id = Lyric;
	TestTrue(TEXT("To kopier i samme trekk gir hver sin Awakening"), Book.GetAwakening(Results, 0) == 1 && Book.GetAwakening(Results, 2) == 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSummonStoreTest, "Hordespill.Summon.Lagring", SummonTest::Flags)
bool FSummonStoreTest::RunTest(const FString&)
{
	using namespace SummonTest;
	/** Bare i minnet, og kan nekte. */
	class FMinne : public FProgressDisk
	{
	public:
		virtual bool Exists(const FString& Name) const override { return Files.Contains(Name); }
		virtual bool Load(TArray<uint8>& Bytes, const FString& Name) const override
		{
			const TArray<uint8>* Found = Files.Find(Name);
			if (Found) { Bytes = *Found; }
			return Found != nullptr;
		}
		virtual bool Save(const TArray<uint8>& Bytes, const FString& Name) override
		{
			if (!bWorks) { return false; }
			Files.Add(Name, Bytes);
			return true;
		}
		TMap<FString, TArray<uint8>> Files;
		bool bWorks = true;
	};
	const TSharedRef<FMinne> Disk = MakeShared<FMinne>();
	const FProgressStore Store(TEXT("SummonTest"), Disk);
	UHordeProgress* Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	Progress->Open(Store);
	TestEqual(TEXT("Uten Starlight skjer ingenting"), Progress->Summon(ESummonBanner::Characters, 10).Num(), 0);
	FRunRecord Run;
	Run.Seconds = 600.f;
	Progress->EndRun(Run);
	TestEqual(TEXT("Foerste runde gir ti gratis"), Progress->GetSummons().FreePulls, SummonRules::WelcomePulls);

	AddExpectedMessage(TEXT("kunne ikke lagres"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 2);
	Disk->bWorks = false;
	TestEqual(TEXT("Et trekk som ikke lagres, vises ikke"), Progress->Summon(ESummonBanner::Characters, 10).Num(), 0);
	TestTrue(TEXT("og bruker ingenting"), Progress->GetSummons().FreePulls == SummonRules::WelcomePulls && Progress->GetSummons().Pulls == 0);
	Disk->bWorks = true;
	TestEqual(TEXT("Neste gang gaar det"), Progress->Summon(ESummonBanner::Characters, 10).Num(), 10);
	const int32 Starlight = Progress->GetWallet().Starlight;
	Disk->bWorks = false;
	TestFalse(TEXT("En gave som ikke lagres, gis ikke"), Progress->GiveCharacter(Juniper).IsSet());
	Disk->bWorks = true;
	TestTrue(TEXT("og kan gis neste gang"), Progress->GiveCharacter(Juniper).IsSet());
	TestFalse(TEXT("En ukjent figur kan ikke gis"), Progress->GiveCharacter(TEXT("finnesikke")).IsSet());

	UHordeProgress* Again = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	Again->Open(Store);
	const FSummonBook& Before = Progress->GetSummons();
	const FSummonBook& After = Again->GetSummons();
	TestTrue(TEXT("Alt er der etter omstart"), After.Pulls == 10 && After.FreePulls == 0 && After.bWelcomed && After.History.Num() == 10 && Again->GetWallet().Starlight == Starlight);
	TestTrue(TEXT("ogsaa det som er trukket"), After.Weapons.OrderIndependentCompareEqual(Before.Weapons) && After.Characters.OrderIndependentCompareEqual(Before.Characters) && After.History[0].Id == Before.History[0].Id);
	TestEqual(TEXT("og hvor langt det er til garantien"), After.GetPullsToFive(ESummonBanner::Characters), Before.GetPullsToFive(ESummonBanner::Characters));
	TestFalse(TEXT("Gaven kommer ikke igjen etter omstart"), Again->GiveCharacter(Juniper).IsSet());
	Again->EndRun(Run);
	TestEqual(TEXT("De gratis trekkene kommer bare en gang"), Again->GetSummons().FreePulls, 0);
	return true;
}

#endif
