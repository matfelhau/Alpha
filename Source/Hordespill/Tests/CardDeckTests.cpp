#include "../Upgrades/CardDeck.h"
#include "../Upgrades/CardPlan.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace CardDeckTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FName Aurora(TEXT("aurora"));
	const FName Lyric(TEXT("lyric"));

	/** Tar ut saa mange som det gaar an. */
	int32 TakeOut(FCardDeck& Deck, bool bLeveled)
	{
		int32 Out = 0;
		for (const FDeckCard& Card : FCardDeck::GetCards(Aurora)) { Out += Card.IsLeveled() == bLeveled && Deck.Toggle(Aurora, Card) ? 1 : 0; }
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardDeckListTest, "Hordespill.Bunke.NittenKortTilHver", CardDeckTest::Flags)
bool FCardDeckListTest::RunTest(const FString&)
{
	for (const TCHAR* Name : { TEXT("aurora"), TEXT("lyric"), TEXT("juniper"), TEXT("tamsin"), TEXT("odette"), TEXT("luna") })
	{
		const TArray<FDeckCard> Cards = FCardDeck::GetCards(Name);
		TestEqual(TEXT("Antall"), Cards.Num(), 19);
		for (const FDeckCard& Card : Cards)
		{
			if (Card.IsLeveled()) { TestTrue(TEXT("Mend er alltid med"), Card.Card != EHordeUpgrade::Mend); continue; }
			const FSpecialCard& Row = SpecialRules::GetCards()[Card.Special];
			if (Row.Kind == ESpecialKind::Signature) { TestTrue(TEXT("Bare hennes eget"), FName(Name) == Row.Owner); }
			if (Row.Kind == ESpecialKind::Helper) { TestFalse(TEXT("Hjelper ikke seg selv"), FName(Name) == Row.Owner); }
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardDeckLimitTest, "Hordespill.Bunke.TolvMaaVaereMed", CardDeckTest::Flags)
bool FCardDeckLimitTest::RunTest(const FString&)
{
	using namespace CardDeckTest;
	FCardDeck Deck;
	TestEqual(TEXT("Alt er med fra start"), Deck.GetNumIn(Aurora), 19);
	TestEqual(TEXT("To med nivaaer kan ut"), TakeOut(Deck, true), FCardPlan::Num - FCardDeck::MinLeveled);
	TestEqual(TEXT("Resten opp til grensen"), TakeOut(Deck, false), 5);
	TestEqual(TEXT("Tolv igjen"), Deck.GetNumIn(Aurora), FCardDeck::MinCards);
	TestEqual(TEXT("Andre figurer har sin egen bunke"), Deck.GetNumIn(Lyric), 19);
	const FDeckCard Power = FCardDeck::GetCards(Aurora)[0];
	TestFalse(TEXT("Ute"), Deck.IsIn(Aurora, Power));
	TestTrue(TEXT("Kan alltid inn igjen"), Deck.Toggle(Aurora, Power) && Deck.IsIn(Aurora, Power) && Deck.GetNumIn(Aurora) == 13);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardDeckSaveTest, "Hordespill.Bunke.LagringenTaalerAndreVersjoner", CardDeckTest::Flags)
bool FCardDeckSaveTest::RunTest(const FString&)
{
	using namespace CardDeckTest;
	FCardDeck Deck;
	TestTrue(TEXT("Tomt naar alt er med"), Deck.Write() == TEXT(""));
	const TArray<FDeckCard> Cards = FCardDeck::GetCards(Aurora);
	Deck.Toggle(Aurora, Cards[4]);
	Deck.Toggle(Lyric, Cards[3]);
	Deck.Toggle(Aurora, Cards.Last());
	FCardDeck Again;
	Again.Read(Deck.Write());
	TestTrue(TEXT("Likt etter lagring"), !Again.IsIn(Aurora, Cards[4]) && !Again.IsIn(Aurora, Cards.Last()) && !Again.IsIn(Lyric, Cards[3]) && Again.GetNumIn(Aurora) == 17 && Again.GetNumIn(Lyric) == 18);

	const TCHAR* const Newer = TEXT("aurora:Frost,Magnet;ny:Power");
	Again.Read(Newer);
	TestTrue(TEXT("Ukjente kort teller ikke"), Again.GetNumIn(Aurora) == 18);
	TestTrue(TEXT("men blir staaende i filen"), Again.Write() == Newer);
	Again.Read(TEXT("aurora:Power,Tempo,Reach,Swift,Magnet,Vitality,Potency,Magnet"));
	TestEqual(TEXT("For mange i filen toemmer ikke bunken"), Again.GetNumIn(Aurora), 17);
	Again.Read(TEXT(";:;aurora;aurora:"));
	TestEqual(TEXT("Rot i filen gir hele bunken"), Again.GetNumIn(Aurora), 19);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardDeckRunTest, "Hordespill.Bunke.KortetKommerAldri", CardDeckTest::Flags)
bool FCardDeckRunTest::RunTest(const FString&)
{
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		FUpgradeSim Sim;
		Sim.Reset(Seed);
		Sim.LeaveOut(EHordeUpgrade::Magnet);
		Sim.AddLevels(20);
		FUpgradeOffer Taken;
		while (Sim.IsChoosing())
		{
			for (const FUpgradeOffer& Entry : Sim.GetOffer()) { TestTrue(TEXT("Ikke i valget"), Entry.Card != EHordeUpgrade::Magnet); }
			Sim.Choose(0, Taken);
		}
		for (const FUpgradeOffer& Gift : Sim.GrantRandom(5)) { TestTrue(TEXT("Ikke i kisten"), Gift.Card != EHordeUpgrade::Magnet); }
		TestEqual(TEXT("Koster ikke et Banish"), Sim.GetBanishes(), UpgradeRules::Banishes);
	}
	return true;
}

#endif
