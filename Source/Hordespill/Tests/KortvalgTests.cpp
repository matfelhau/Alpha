#include "../HordeRoster.h"
#include "../Meny/KortOeyeblikk.h"
#include "../Meny/MenyActor.h"
#include "../Meny/MenyFigurer.h"
#include "../Upgrades/HordeUpgrades.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKortPasserTest, "Hordespill.Kortvalg.GoodWithBareForEvnerFigurenHar", KortvalgTest::Flags)
bool FKortPasserTest::RunTest(const FString&)
{
	const TArray<FName> Aurora = { TEXT("RadiantArc"), TEXT("Trail"), TEXT("Burst") };
	const TArray<FName> Lyric = { TEXT("PowerChord") };
	TestTrue(TEXT("Reach og sveipet"), UpgradeRules::GetGoodWith(EHordeUpgrade::Reach, Aurora) == TEXT("RadiantArc"));
	TestTrue(TEXT("Power og Burst"), UpgradeRules::GetGoodWith(EHordeUpgrade::Power, Aurora) == TEXT("Burst"));
	TestTrue(TEXT("Tempo og ringene"), UpgradeRules::GetGoodWith(EHordeUpgrade::Tempo, Lyric) == TEXT("PowerChord"));
	TestTrue(TEXT("Reach og sparket"), UpgradeRules::GetGoodWith(EHordeUpgrade::Reach, { TEXT("FlareKick") }) == TEXT("FlareKick"));
	TestTrue(TEXT("Tempo og bladringen"), UpgradeRules::GetGoodWith(EHordeUpgrade::Tempo, { TEXT("PetalRing") }) == TEXT("PetalRing"));
	TestTrue(TEXT("Ikke en evne hun mangler"), UpgradeRules::GetGoodWith(EHordeUpgrade::Power, Lyric) == FName());
	for (const EHordeUpgrade Card : { EHordeUpgrade::Swift, EHordeUpgrade::Magnet, EHordeUpgrade::Vitality, EHordeUpgrade::Mend })
	{
		TestTrue(TEXT("Hjelper ingen evne spesielt"), UpgradeRules::GetGoodWith(Card, Aurora) == FName());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKortProsentTest, "Hordespill.Kortvalg.TallenePaaBaksidenStemmer", KortvalgTest::Flags)
bool FKortProsentTest::RunTest(const FString&)
{
	TestEqual(TEXT("Power paa topp"), UpgradeRules::GetPercent(EHordeUpgrade::Power, UpgradeRules::MaxLevel), 100);
	TestEqual(TEXT("Tempo nivaa 3"), UpgradeRules::GetPercent(EHordeUpgrade::Tempo, 3), 36);
	for (int32 Level = 1; Level <= UpgradeRules::MaxLevel; ++Level)
	{
		FUpgradeSim Sim;
		Sim.Reset(1);
		Sim.Give(EHordeUpgrade::Reach, Level);
		TestEqual(TEXT("Det samme som virker i runden"), FMath::RoundToInt32((Sim.GetFactors().Area - 1.f) * 100.f), UpgradeRules::GetPercent(EHordeUpgrade::Reach, Level));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKortOeyeblikkTest, "Hordespill.Kortvalg.OeyeblikketGaarOgKanHoppesOver", KortvalgTest::Flags)
bool FKortOeyeblikkTest::RunTest(const FString&)
{
	FKortOeyeblikk Moment;
	TestFalse(TEXT("Av fra starten"), Moment.IsOn() || Moment.Tick(1.f));
	TestEqual(TEXT("Alt er framme naar det er av"), Moment.GetPart(0.f, 1.f), 1.f);
	Moment.Start(2.f);
	TestFalse(TEXT("Ikke ferdig"), Moment.Tick(0.1f));
	Moment.Skip();
	TestFalse(TEXT("Trykket som valgte kortet, hopper ikke over"), Moment.Tick(0.01f));
	TestEqual(TEXT("Halvveis"), Moment.GetPart(0.01f, 0.21f), 0.5f, 0.001f);
	Moment.Tick(0.3f);
	Moment.Skip();
	TestTrue(TEXT("Ferdig med en gang"), Moment.Tick(0.01f));
	TestFalse(TEXT("Melder bare en gang"), Moment.Tick(1.f) || Moment.IsOn());
	Moment.Start(1.f);
	int32 Done = 0;
	for (int32 Step = 0; Step < 30; ++Step) { Done += Moment.Tick(0.05f) ? 1 : 0; }
	TestEqual(TEXT("Gaar ogsaa av seg selv"), Done, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKortElementTest, "Hordespill.Kortvalg.BareKortTilElementetFaarFarge", KortvalgTest::Flags)
bool FKortElementTest::RunTest(const FString&)
{
	for (int32 Index = 0; Index < static_cast<int32>(EHordeUpgrade::Count); ++Index)
	{
		const EHordeUpgrade Upgrade = static_cast<EHordeUpgrade>(Index);
		const FMenyKort Card = UHordeUpgrades::MakeCard(Upgrade, EHordeElement::Sound, 1);
		TestEqual(TEXT("Farge"), Card.Element.IsSet(), Upgrade == EHordeUpgrade::Potency);
		TestTrue(TEXT("Riktig element"), !Card.Element.IsSet() || *Card.Element == EHordeElement::Sound);
		TestEqual(TEXT("En linje per nivaa paa baksiden"), Card.LevelTexts.Num(), FUpgradeSim::GetMaxLevel(Upgrade));
	}
	TestEqual(TEXT("Nivaa 3"), UHordeUpgrades::GetLevelText(EHordeUpgrade::Power, 3), FString(TEXT("+60%")));
	for (const FMenyFigur& Figure : MenyFigurer::All())
	{
		for (const FMenyEvne& Ability : Figure.Abilities) { TestFalse(TEXT("Alle evner kan finnes paa navnet i listen"), Ability.Id.IsNone()); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKortNyttElementTest, "Hordespill.Kortvalg.ElementNummerToBlirLiggende", KortvalgTest::Flags)
bool FKortNyttElementTest::RunTest(const FString&)
{
	int32 Seen = 0;
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		FUpgradeSim Sim;
		Sim.Reset(Seed);
		Sim.SetElements(3);
		Sim.AddLevels(UpgradeRules::ElementFrom + 1);
		FUpgradeOffer Taken;
		for (int32 Pick = 1; Pick < UpgradeRules::ElementFrom; ++Pick) { Sim.Choose(0, Taken); }
		const int32 Place = Sim.GetOffer().IndexOfByPredicate([](const FUpgradeOffer& Entry) { return Entry.IsElement(); });
		if (Place == INDEX_NONE) { continue; }
		++Seen;
		const FUpgradeOffer Card = Sim.GetOffer()[Place];
		TestTrue(TEXT("Verken Banish eller Hold"), !Sim.Banish(Place) && !Sim.Hold(Place));
		TestTrue(TEXT("Reroll"), Sim.Reroll());
		int32 Count = 0;
		for (const FUpgradeOffer& Entry : Sim.GetOffer()) { Count += Entry.IsElement() && Entry.Element == Card.Element ? 1 : 0; }
		TestTrue(TEXT("Det samme elementet, en gang, og fortsatt tre kort"), Count == 1 && Sim.GetOffer().Num() == 3);
		Sim.Choose(Sim.GetOffer().IndexOfByPredicate([](const FUpgradeOffer& Entry) { return !Entry.IsElement(); }), Taken);
		TestFalse(TEXT("Reroll flytter ikke naar det kommer igjen"), Sim.GetOffer().ContainsByPredicate([](const FUpgradeOffer& Entry) { return Entry.IsElement(); }));
	}
	TestTrue(TEXT("Kortet kom"), Seen > 0);
	return true;
}

#endif
