#include "../Evner/TeamSim.h"
#include "../Upgrades/CardPlan.h"
#include "../Upgrades/UpgradeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SpecialCardTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	int32 FindSpecial(const FUpgradeSim& Sim)
	{
		return Sim.GetOffer().IndexOfByPredicate([](const FUpgradeOffer& Entry) { return Entry.IsSpecial(); });
	}

	/** Tar et vanlig kort. */
	void Skip(FUpgradeSim& Sim)
	{
		FUpgradeOffer Taken;
		Sim.Choose(Sim.GetOffer().Num() - 1, Taken);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpecialTableTest, "Hordespill.Spesialkort.TabellenHengerSammen", SpecialCardTest::Flags)
bool FSpecialTableTest::RunTest(const FString&)
{
	const TConstArrayView<FSpecialCard> Cards = SpecialRules::GetCards();
	for (int32 Index = 0; Index < Cards.Num(); ++Index)
	{
		TestEqual(TEXT("Egen noekkel"), SpecialRules::FindById(Cards[Index].Id), Index);
		TestEqual(TEXT("Ett kort per eier"), SpecialRules::Find(Cards[Index].Kind, Cards[Index].Owner), Index);
		const bool bNeedsAbility = Cards[Index].Kind == ESpecialKind::Signature || Cards[Index].Kind == ESpecialKind::Helper;
		TestTrue(TEXT("Evne paa kortene til figurene"), bNeedsAbility == (Cards[Index].Ability != nullptr));
		// Helper-kortet maa gjelde evnen hun faktisk hjelper med.
		if (Cards[Index].Kind == ESpecialKind::Helper) { TestTrue(TEXT("Hjelpeevnen"), TeamRules::GetAssist({ FName(Cards[Index].Ability) }) == FName(Cards[Index].Ability)); }
	}
	// Bare disse to virker en gang til med en gang. De andre bruker opp noe, eller kan bare vaere i gang en om gangen.
	for (const FSpecialCard& Card : Cards)
	{
		if (Card.Effect == ESpecialEffect::Twice || Card.Effect == ESpecialEffect::ExtraRing || Card.Effect == ESpecialEffect::HelperTwice) { TestTrue(TEXT("Kan gjentas"), FName(Card.Ability) == TEXT("Burst") || FName(Card.Ability) == TEXT("Encore")); }
	}
	const TArray<int32> Start = SpecialRules::GetStarting(TEXT("aurora"), { FName(TEXT("lyric")), FName(TEXT("juniper")) });
	TestTrue(TEXT("Eget kort og ett per hjelper"), Start.Num() == 3 && Cards[Start[0]].Kind == ESpecialKind::Signature && Cards[Start[1]].Kind == ESpecialKind::Helper);
	TestEqual(TEXT("Ukjent figur uten hjelpere"), SpecialRules::GetStarting(TEXT("ingen"), {}).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpecialOnceTest, "Hordespill.Spesialkort.KommerEnGangOgGirIngenNivaaer", SpecialCardTest::Flags)
bool FSpecialOnceTest::RunTest(const FString&)
{
	const int32 Toll = SpecialRules::FindById(TEXT("LastToll"));
	FUpgradeSim Sim;
	Sim.Reset(4);
	Sim.AddLevels(80);
	Sim.AddSpecial(Toll, true);
	TestEqual(TEXT("Tilbudet som ligger der, er det samme"), SpecialCardTest::FindSpecial(Sim), INDEX_NONE);
	SpecialCardTest::Skip(Sim);
	int32 Index = SpecialCardTest::FindSpecial(Sim);
	TestTrue(TEXT("Kommer i det neste, med to vanlige"), Index != INDEX_NONE && Sim.GetOffer().Num() == UpgradeRules::CardsPerOffer);
	if (Index == INDEX_NONE) { return false; }
	TestTrue(TEXT("Kan ikke fjernes eller spares"), !Sim.Banish(Index) && !Sim.Hold(Index));
	TestTrue(TEXT("Blir liggende etter Reroll"), Sim.Reroll() && SpecialCardTest::FindSpecial(Sim) != INDEX_NONE);
	TestEqual(TEXT("Auto Pick tar det"), FCardPlan().Pick(Sim.GetOffer()), SpecialCardTest::FindSpecial(Sim));
	int32 Before = 0;
	for (int32 Card = 0; Card < static_cast<int32>(EHordeUpgrade::Count); ++Card) { Before += Sim.GetTaken(static_cast<EHordeUpgrade>(Card)); }
	const int32 Waiting = Sim.GetWaiting();
	FUpgradeOffer Taken;
	TestTrue(TEXT("Tas"), Sim.Choose(SpecialCardTest::FindSpecial(Sim), Taken) && Taken.Special == Toll);
	int32 After = 0;
	for (int32 Card = 0; Card < static_cast<int32>(EHordeUpgrade::Count); ++Card) { After += Sim.GetTaken(static_cast<EHordeUpgrade>(Card)); }
	TestTrue(TEXT("Koster ett valg, gir ingen nivaaer"), After == Before && Sim.GetWaiting() == Waiting - 1);
	TestTrue(TEXT("Virker"), Sim.GetFactors().bToll && !Sim.GetFactors().bLanternDust);
	Sim.AddSpecial(Toll, true);
	for (int32 Pick = 0; Pick < 40; ++Pick)
	{
		TestEqual(TEXT("Aldri igjen"), SpecialCardTest::FindSpecial(Sim), INDEX_NONE);
		SpecialCardTest::Skip(Sim);
	}
	Sim.Reset(4);
	TestTrue(TEXT("Ny runde"), Sim.GetSpecials().Num() == 0 && !Sim.GetFactors().bToll);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpecialRareTest, "Hordespill.Spesialkort.SjeldneOgAldriSammenMedFusionEllerElement", SpecialCardTest::Flags)
bool FSpecialRareTest::RunTest(const FString&)
{
	int32 Seen = 0;
	int32 Offers = 0;
	for (int32 Seed = 1; Seed <= 300; ++Seed)
	{
		FUpgradeSim Sim;
		Sim.Reset(Seed);
		Sim.SetElements(2);
		Sim.SetFusion(EHordeUpgrade::Power);
		for (const int32 Card : SpecialRules::GetStarting(TEXT("aurora"), { FName(TEXT("lyric")) })) { Sim.AddSpecial(Card); }
		Sim.AddLevels(14);
		for (int32 Number = 1; Sim.IsChoosing(); ++Number)
		{
			int32 Special = 0;
			int32 Rare = 0;
			for (const FUpgradeOffer& Entry : Sim.GetOffer())
			{
				Special += Entry.IsSpecial() ? 1 : 0;
				Rare += Entry.IsElement() || Entry.bFusion ? 1 : 0;
			}
			TestTrue(TEXT("Ett om gangen, og alene om plassen"), Special == 0 || (Special == 1 && Rare == 0));
			TestTrue(TEXT("Ikke i de foerste"), Special == 0 || Number >= SpecialRules::From);
			if (Number >= SpecialRules::From && Rare == 0) { ++Offers; Seen += Special; }
			SpecialCardTest::Skip(Sim);
		}
	}
	TestEqual(TEXT("Sjansen"), static_cast<float>(Seen) / Offers, SpecialRules::Chance, 0.03f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpecialApplyTest, "Hordespill.Spesialkort.HvertKortEndrerSitt", SpecialCardTest::Flags)
bool FSpecialApplyTest::RunTest(const FString&)
{
	FUpgradeFactors Factors;
	for (const TCHAR* Id : { TEXT("SecondDawn"), TEXT("OpenGate"), TEXT("CurtainCall"), TEXT("LanternDust"), TEXT("DrySummer") }) { SpecialRules::Apply(SpecialRules::FindById(Id), Factors); }
	TestTrue(TEXT("Evnen"), Factors.TwiceAbility == TEXT("Burst"));
	FUpgradeFactors Ronja;
	SpecialRules::Apply(SpecialRules::FindById(TEXT("QuickMatch")), Ronja);
	TestTrue(TEXT("Evner som bruker opp noe, blir raskere klare i stedet"), Ronja.SoonerAbility == TEXT("Flashpoint") && Ronja.SoonerWait == SpecialRules::SoonerWait && Ronja.TwiceAbility.IsNone());
	TestTrue(TEXT("Foerste hjelper"), Factors.Helpers[0].Id == TEXT("clementine") && Factors.Helpers[0].Wait == SpecialRules::HelperWait && Factors.Helpers[0].TwiceEvery == 0);
	TestTrue(TEXT("Andre hjelper"), Factors.Helpers[1].Id == TEXT("lyric") && Factors.Helpers[1].Wait == 1.f && Factors.Helpers[1].TwiceEvery == SpecialRules::HelperTwiceEvery);
	TestTrue(TEXT("Lyset og reaksjonen"), Factors.bLanternDust && !Factors.bToll && Factors.ReactionReach == SpecialRules::ReactionReach);
	TestEqual(TEXT("Kortet til Wildfire roerer ikke dampen"), Factors.SteamReach, 1.f);
	FUpgradeFactors Steam;
	SpecialRules::Apply(SpecialRules::Find(ESpecialKind::Reaction, TEXT("Steam")), Steam);
	TestTrue(TEXT("Kortet til dampen"), Steam.SteamReach == SpecialRules::SteamReach && Steam.ReactionReach == 1.f);
	TestTrue(TEXT("De vanlige tallene staar"), Factors.Damage == 1.f && Factors.AttackSpeed == 1.f && Factors.Area == 1.f && Factors.MaxHealth == 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossCardTest, "Hordespill.Spesialkort.KlokkenOgLysetHolderTakten", SpecialCardTest::Flags)
bool FBossCardTest::RunTest(const FString&)
{
	// Like mange slag uansett bildefrekvens.
	for (const float Fps : { 30.f, 60.f, 144.f })
	{
		FBossCardSim Sim;
		int32 Tolls = 0;
		int32 Dusts = 0;
		for (int32 Frame = 0; Frame < FMath::RoundToInt32(60.5f * Fps); ++Frame)
		{
			Sim.Step(1.f / Fps, true, true);
			Tolls += Sim.HasTolled() ? 1 : 0;
			Dusts += Sim.HasDusted() ? 1 : 0;
			if (Sim.HasTolled()) { TestTrue(TEXT("Ringen begynner i midten"), Sim.IsRinging() && Sim.GetRing() == 0.f); }
		}
		TestEqual(TEXT("Klokken"), Tolls, 5);
		TestEqual(TEXT("Lyset"), Dusts, 60);
	}
	FBossCardSim Without;
	for (int32 Frame = 0; Frame < 3000; ++Frame)
	{
		Without.Step(0.02f, false, false);
		TestFalse(TEXT("Ingenting uten kortene"), Without.HasTolled() || Without.HasDusted() || Without.IsRinging());
	}
	return true;
}

#endif
