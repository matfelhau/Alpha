#include "../Upgrades/UpgradeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace KortvalgTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	bool Has(const TArray<FUpgradeOffer>& Offer, EHordeUpgrade Card)
	{
		return Offer.ContainsByPredicate([Card](const FUpgradeOffer& Entry) { return Entry.Card == Card && !Entry.bFusion; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKortRerollTest, "Hordespill.Kortvalg.RerollGirAndreKort", KortvalgTest::Flags)
bool FKortRerollTest::RunTest(const FString&)
{
	for (int32 Seed = 1; Seed <= 60; ++Seed)
	{
		FUpgradeSim Sim;
		Sim.Reset(Seed);
		TestFalse(TEXT("Ikke uten et valg"), Sim.Reroll());
		Sim.AddLevels(2);
		for (int32 Number = 0; Number < UpgradeRules::Rerolls; ++Number)
		{
			const TArray<FUpgradeOffer> Before = Sim.GetOffer();
			TestTrue(TEXT("Reroll"), Sim.Reroll());
			TestEqual(TEXT("Fortsatt tre kort"), Sim.GetOffer().Num(), 3);
			for (const FUpgradeOffer& Entry : Sim.GetOffer()) { TestFalse(TEXT("Ingen av de samme kortene"), KortvalgTest::Has(Before, Entry.Card)); }
		}
		TestTrue(TEXT("Saa er de brukt opp"), Sim.GetRerolls() == 0 && !Sim.Reroll());
		TestEqual(TEXT("Koster ikke et valg"), Sim.GetWaiting(), 2);
		Sim.Reset(Seed);
		TestEqual(TEXT("Ny runde gir nye"), Sim.GetRerolls(), UpgradeRules::Rerolls);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKortBanishTest, "Hordespill.Kortvalg.BanishFjernerUtRunden", KortvalgTest::Flags)
bool FKortBanishTest::RunTest(const FString&)
{
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		FUpgradeSim Sim;
		Sim.Reset(Seed);
		Sim.AddLevels(200);
		const TArray<FUpgradeOffer> Before = Sim.GetOffer();
		TestFalse(TEXT("Det finnes ikke et fjerde kort"), Sim.Banish(3));
		TestTrue(TEXT("Banish"), Sim.Banish(1));
		TestFalse(TEXT("Bare en gang"), Sim.Banish(0));
		TestEqual(TEXT("Et nytt kort tar plassen"), Sim.GetOffer().Num(), 3);
		TestTrue(TEXT("De to andre ligger"), Sim.GetOffer()[0] == Before[0] && Sim.GetOffer()[2] == Before[2]);
		TestFalse(TEXT("Det nye er ikke et av de andre"), Sim.GetOffer()[1].Card == Before[0].Card || Sim.GetOffer()[1].Card == Before[2].Card);
		const EHordeUpgrade Gone = Before[1].Card;
		bool bSeen = false;
		FUpgradeOffer Taken;
		for (int32 Pick = 0; Pick < 100 && Sim.IsChoosing(); ++Pick)
		{
			bSeen |= KortvalgTest::Has(Sim.GetOffer(), Gone);
			Sim.Choose(0, Taken);
		}
		TestFalse(TEXT("Kommer aldri igjen i valgene"), bSeen);
		TestFalse(TEXT("eller i kistene"), KortvalgTest::Has(Sim.GrantRandom(20), Gone));
		TestEqual(TEXT("Uten nivaaer"), Sim.GetTaken(Gone), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKortHoldTest, "Hordespill.Kortvalg.HoldKommerIgjenVedNesteNivaa", KortvalgTest::Flags)
bool FKortHoldTest::RunTest(const FString&)
{
	for (int32 Seed = 1; Seed <= 60; ++Seed)
	{
		FUpgradeSim Sim;
		Sim.Reset(Seed);
		Sim.AddLevels(1);
		const FUpgradeOffer Kept = Sim.GetOffer()[2];
		TestTrue(TEXT("Hold"), Sim.Hold(2));
		TestTrue(TEXT("Kortet ligger der fortsatt, og valget gjenstaar"), Sim.GetOffer()[2] == Kept && Sim.GetWaiting() == 1);
		TestFalse(TEXT("Bare ett om gangen"), Sim.Hold(0));
		FUpgradeOffer Taken;
		Sim.Choose(0, Taken);
		TestFalse(TEXT("Runden gaar videre"), Sim.IsChoosing());
		Sim.AddLevels(1);
		TestTrue(TEXT("Foerst neste gang, med de samme stjernene"), Sim.GetOffer()[0] == Kept);
		TestEqual(TEXT("Sammen med to andre"), Sim.GetOffer().Num(), 3);
		TestFalse(TEXT("Kortet kommer ikke to ganger"), Sim.GetOffer()[1].Card == Kept.Card || Sim.GetOffer()[2].Card == Kept.Card);
		Sim.Choose(1, Taken);
		TestTrue(TEXT("Og bare den ene gangen"), Sim.GetHeld() == EHordeUpgrade::Count && Sim.GetHolds() == 0);

		// Tar man kortet likevel, er ikke Hold brukt opp.
		Sim.Reset(Seed);
		Sim.AddLevels(1);
		Sim.Hold(1);
		Sim.Choose(1, Taken);
		TestTrue(TEXT("Hold er ikke brukt"), Sim.GetHolds() == UpgradeRules::Holds && Sim.GetHeld() == EHordeUpgrade::Count);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKortSpecialTest, "Hordespill.Kortvalg.FusionOgMendKanIkkeFjernes", KortvalgTest::Flags)
bool FKortSpecialTest::RunTest(const FString&)
{
	FUpgradeSim Sim;
	Sim.Reset(4);
	Sim.SetFusion(EHordeUpgrade::Power);
	for (int32 Index = 0; Index < static_cast<int32>(EHordeUpgrade::Mend); ++Index) { Sim.Give(static_cast<EHordeUpgrade>(Index), UpgradeRules::MaxLevel); }
	Sim.AddLevels(1);
	TestTrue(TEXT("Bare Fusion og Mend er igjen"), Sim.GetOffer().Num() == 2 && Sim.GetOffer()[0].bFusion && Sim.GetOffer()[1].Card == EHordeUpgrade::Mend);
	for (int32 Index = 0; Index < 2; ++Index) { TestTrue(TEXT("Verken Banish eller Hold"), !Sim.Banish(Index) && !Sim.Hold(Index)); }
	TestTrue(TEXT("Ingenting er brukt"), Sim.GetBanishes() == UpgradeRules::Banishes && Sim.GetHolds() == UpgradeRules::Holds);
	TestTrue(TEXT("Fusion overlever Reroll"), Sim.Reroll() && Sim.GetOffer()[0].bFusion);

	// Et kort som naar toppen mens det er spart, kommer ikke igjen.
	Sim.Reset(4);
	Sim.AddLevels(1);
	const EHordeUpgrade Kept = Sim.GetOffer()[0].Card;
	Sim.Hold(0);
	Sim.Give(Kept, UpgradeRules::MaxLevel);
	FUpgradeOffer Taken;
	Sim.Choose(1, Taken);
	Sim.AddLevels(1);
	TestFalse(TEXT("Aldri over toppen"), KortvalgTest::Has(Sim.GetOffer(), Kept));
	return true;
}

#endif
