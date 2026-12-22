#include "../Upgrades/UpgradeSim.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SecondElementTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	int32 FindElement(const FUpgradeSim& Sim)
	{
		for (int32 Index = 0; Index < Sim.GetOffer().Num(); ++Index)
		{
			if (Sim.GetOffer()[Index].IsElement()) { return Index; }
		}
		return INDEX_NONE;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSecondElementOfferTest, "Hordespill.Powerups.ElementNummerToKommerSomKort", SecondElementTest::Flags)
bool FSecondElementOfferTest::RunTest(const FString& Parameters)
{
	using namespace SecondElementTest;
	bool bSeen[2] = {};
	for (int32 Seed = 1; Seed <= 30; ++Seed)
	{
		FUpgradeSim Sim;
		Sim.Reset(Seed);
		Sim.SetElements(2);
		Sim.AddLevels(20);
		FUpgradeOffer Taken;
		// Tas foerst andre gang det kommer.
		for (int32 Number = 1; Number <= 20; ++Number)
		{
			const int32 Place = FindElement(Sim);
			const bool bWanted = Number == UpgradeRules::ElementFrom || Number == UpgradeRules::ElementFrom + UpgradeRules::ElementEvery;
			if (!TestEqual(TEXT("Kommer til fast tid, og ikke etter at det er tatt"), Place != INDEX_NONE, bWanted)) { return false; }
			TestEqual(TEXT("Fortsatt tre kort"), Sim.GetOffer().Num(), UpgradeRules::CardsPerOffer);
			if (Place != INDEX_NONE)
			{
				const int32 Element = Sim.GetOffer()[Place].Element;
				if (!TestTrue(TEXT("Et element som finnes"), Element >= 0 && Element < 2)) { return false; }
				bSeen[Element] = true;
			}
			if (Number == UpgradeRules::ElementFrom + UpgradeRules::ElementEvery)
			{
				const FUpgradeFactors Before = Sim.GetFactors();
				TestTrue(TEXT("Kan tas"), Sim.Choose(Place, Taken) && Taken.IsElement() && Sim.HasSecondElement());
				const FUpgradeFactors After = Sim.GetFactors();
				TestTrue(TEXT("Gir ingen nivaaer"), Before.EffectStrength == After.EffectStrength && Before.Damage == After.Damage);
				TestEqual(TEXT("Teller som ett valg"), Sim.GetWaiting(), 20 - Number);
			}
			else { Sim.Choose(Place == 0 ? 1 : 0, Taken); }
		}
		Sim.Reset(Seed);
		TestFalse(TEXT("Ny runde starter med ett element"), Sim.HasSecondElement());
		Sim.AddLevels(10);
		for (int32 Number = 1; Number <= 10; ++Number)
		{
			TestEqual(TEXT("Uten valg kommer det aldri"), FindElement(Sim), INDEX_NONE);
			Sim.Choose(0, Taken);
		}
	}
	TestTrue(TEXT("Begge elementene dukker opp"), bSeen[0] && bSeen[1]);
	return true;
}

#endif
