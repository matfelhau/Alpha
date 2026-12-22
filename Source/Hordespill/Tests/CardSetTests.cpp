#include "../Upgrades/UpgradeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace CardSetTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardSetFillTest, "Hordespill.Kortsett.TreAvSammeSlagGirFordelenEnGang", CardSetTest::Flags)
bool FCardSetFillTest::RunTest(const FString&)
{
	FCardSets Sets;
	Sets.Add(EHordeUpgrade::Power);
	Sets.Add(EHordeUpgrade::Reach);
	Sets.Add(EHordeUpgrade::Tempo);
	FUpgradeFactors None;
	Sets.Apply(None);
	TestEqual(TEXT("To er ikke nok"), None.Damage, 1.f);
	TestEqual(TEXT("Hvert slag for seg"), Sets.GetCount(EHordeSet::Speed), 1);
	Sets.Add(EHordeUpgrade::Potency);
	TestTrue(TEXT("Angrep er fullt"), Sets.IsDone(EHordeSet::Attack) && Sets.GetLatest() == EHordeSet::Attack && Sets.GetNumDone() == 1);
	for (int32 Card = 0; Card < 6; ++Card) { Sets.Add(EHordeUpgrade::Power); }
	TestEqual(TEXT("Stopper paa tre"), Sets.GetCount(EHordeSet::Attack), SetRules::Need);
	FUpgradeFactors One;
	Sets.Apply(One);
	TestEqual(TEXT("Mer skade, en gang"), One.Damage, SetRules::Damage);
	TestTrue(TEXT("Ingenting annet"), One.AttackSpeed == 1.f && One.MaxHealth == 1.f && One.Area == 1.f);
	Sets.Reset();
	TestTrue(TEXT("Ny runde"), Sets.GetNumDone() == 0 && Sets.GetLatest() == EHordeSet::Count && Sets.GetCount(EHordeSet::Attack) == 0);
	// Settene er et tillegg, og aldri bedre enn et nivaa av kortene det handler om.
	TestTrue(TEXT("Svakere enn ett nivaa"), SetRules::Damage < 1.f + UpgradeRules::Power && SetRules::AttackSpeed < 1.f + UpgradeRules::Tempo && SetRules::MaxHealth < 1.f + UpgradeRules::Vitality);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardSetRunTest, "Hordespill.Kortsett.ValgOgKisterTellerMenIkkeFusionOgElement", CardSetTest::Flags)
bool FCardSetRunTest::RunTest(const FString&)
{
	auto Sum = [](const FCardSets& Sets)
	{
		int32 Cards = 0;
		for (int32 Set = 0; Set < SetRules::Num; ++Set) { Cards += Sets.GetCount(static_cast<EHordeSet>(Set)); }
		return Cards;
	};
	FUpgradeSim Sim;
	Sim.Reset(5);
	Sim.AddLevels(1);
	const float Before = Sim.GetFactors().Damage;
	FUpgradeOffer Taken;
	Sim.Choose(0, Taken);
	TestTrue(TEXT("Ett kort teller en gang uansett stjerner"), Sum(Sim.GetSets()) == 1 && Before == 1.f);
	Sim.GrantRandom(1);
	TestEqual(TEXT("Kister teller"), Sum(Sim.GetSets()), 2);

	Sim.Reset(6);
	Sim.SetFusion(EHordeUpgrade::Power);
	Sim.Give(EHordeUpgrade::Power, UpgradeRules::MaxLevel);
	Sim.AddLevels(1);
	const int32 Fusion = Sim.GetOffer().IndexOfByPredicate([](const FUpgradeOffer& Entry) { return Entry.bFusion; });
	TestTrue(TEXT("Fusion teller ikke"), Sim.Choose(Fusion, Taken) && Taken.bFusion && Sum(Sim.GetSets()) == 0);

	Sim.Reset(7);
	Sim.SetElements(2);
	Sim.AddLevels(200);
	bool bSeen = false;
	for (int32 Pick = 0; Pick < 60 && !bSeen; ++Pick)
	{
		const int32 Element = Sim.GetOffer().IndexOfByPredicate([](const FUpgradeOffer& Entry) { return Entry.IsElement(); });
		const int32 Cards = Sum(Sim.GetSets());
		Sim.Choose(FMath::Max(0, Element), Taken);
		if (Element != INDEX_NONE) { bSeen = true; TestEqual(TEXT("Elementet teller ikke"), Sum(Sim.GetSets()), Cards); }
	}
	TestTrue(TEXT("Elementet kom"), bSeen);
	return true;
}

#endif
