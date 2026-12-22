#include "../ChordSim.h"
#include "../HordeRoster.h"
#include "../HordespillTypes.h"
#include "../Meny/MenyActor.h"
#include "../PickupSim.h"
#include "../SlashSim.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace UpgradeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr int32 NumLeveled = static_cast<int32>(EHordeUpgrade::Mend);

	bool Has(const TArray<FUpgradeOffer>& Offer, EHordeUpgrade Card)
	{
		return Offer.ContainsByPredicate([Card](const FUpgradeOffer& Entry) { return Entry.Card == Card; });
	}

	bool HasFive(const TArray<FUpgradeOffer>& Offer)
	{
		return Offer.ContainsByPredicate([](const FUpgradeOffer& Entry) { return Entry.Stars == 5; });
	}

	bool AllDifferent(const TArray<FUpgradeOffer>& Offer)
	{
		TSet<EHordeUpgrade> Cards;
		for (const FUpgradeOffer& Entry : Offer) { Cards.Add(Entry.Card); }
		return Cards.Num() == Offer.Num();
	}

	/** Tar det foerste kortet til det er tatt Count ganger. */
	void TakeFirst(FUpgradeSim& Sim, int32 Count)
	{
		Sim.AddLevels(Count);
		FUpgradeOffer Card;
		for (int32 Index = 0; Index < Count; ++Index) { Sim.Choose(0, Card); }
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUpgradeQueueTest, "Hordespill.Powerups.HvertNivaaGirEttValg", UpgradeTest::Flags)
bool FUpgradeQueueTest::RunTest(const FString&)
{
	FExpProgress Progress;
	FUpgradeSim Sim;
	Sim.Reset(1);
	TestFalse(TEXT("Ingen valg foer det foerste nivaaet"), Sim.IsChoosing());
	Sim.AddLevels(Progress.Add(4));
	TestFalse(TEXT("4 EXP er ikke nok"), Sim.IsChoosing());
	Sim.AddLevels(Progress.Add(14));
	TestEqual(TEXT("18 EXP gir to valg"), Sim.GetWaiting(), 2);
	FUpgradeOffer Card;
	TestFalse(TEXT("Det finnes ikke et fjerde kort"), Sim.Choose(3, Card));
	TestFalse(TEXT("eller et negativt"), Sim.Choose(-1, Card));
	const FUpgradeOffer Wanted = Sim.GetOffer()[1];
	TestTrue(TEXT("Velger det andre kortet"), Sim.Choose(1, Card) && Card == Wanted);
	TestEqual(TEXT("Kortet har nivaaene stjernene gir"), Sim.GetTaken(Wanted.Card), Wanted.Stars - 2);
	TestTrue(TEXT("Neste valg ligger klart"), Sim.IsChoosing() && Sim.GetWaiting() == 1);
	Sim.Choose(0, Card);
	TestFalse(TEXT("Saa gaar runden videre"), Sim.IsChoosing());
	TestFalse(TEXT("Et ekstra trykk gir ingenting"), Sim.Choose(0, Card));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUpgradeOfferTest, "Hordespill.Powerups.TreUlikeKortOgTak", UpgradeTest::Flags)
bool FUpgradeOfferTest::RunTest(const FString&)
{
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		FUpgradeSim Sim;
		Sim.Reset(Seed);
		const int32 Total = UpgradeTest::NumLeveled * UpgradeRules::MaxLevel;
		Sim.AddLevels(Total + 3);
		FUpgradeOffer Card;
		for (int32 Pick = 0; Pick < 500 && Sim.IsChoosing(); ++Pick)
		{
			const TArray<FUpgradeOffer>& Offer = Sim.GetOffer();
			if (!TestTrue(TEXT("Alle kortene er ulike"), UpgradeTest::AllDifferent(Offer))) { return false; }
			int32 Open = 0;
			for (int32 Index = 0; Index < UpgradeTest::NumLeveled; ++Index) { Open += Sim.GetTaken(static_cast<EHordeUpgrade>(Index)) < UpgradeRules::MaxLevel ? 1 : 0; }
			if (!TestEqual(TEXT("Mend fyller bare paa naar det mangler kort"), UpgradeTest::Has(Offer, EHordeUpgrade::Mend), Open < UpgradeRules::CardsPerOffer)) { return false; }
			if (!TestEqual(TEXT("Antall kort"), Offer.Num(), FMath::Min(Open + 1, UpgradeRules::CardsPerOffer))) { return false; }
			for (const FUpgradeOffer& Entry : Offer)
			{
				if (!TestTrue(TEXT("3 til 5 stjerner"), Entry.Stars >= 3 && Entry.Stars <= 5)) { return false; }
				if (Entry.Card != EHordeUpgrade::Mend && !TestTrue(TEXT("Aldri flere stjerner enn nivaaer igjen"), Sim.GetTaken(Entry.Card) + Entry.GetLevels() <= UpgradeRules::MaxLevel)) { return false; }
			}
			Sim.Choose(0, Card);
		}
		for (int32 Index = 0; Index < UpgradeTest::NumLeveled; ++Index)
		{
			TestEqual(TEXT("Alle kortene naar taket og stopper der"), Sim.GetTaken(static_cast<EHordeUpgrade>(Index)), UpgradeRules::MaxLevel);
		}
		TestTrue(TEXT("Resten ble Mend"), Sim.GetTaken(EHordeUpgrade::Mend) >= 3);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUpgradeResetTest, "Hordespill.Powerups.DoedOgNyRundeToemmer", UpgradeTest::Flags)
bool FUpgradeResetTest::RunTest(const FString&)
{
	FUpgradeSim Sim;
	Sim.Reset(7);
	Sim.AddLevels(2);
	const TArray<FUpgradeOffer> First = Sim.GetOffer();
	FUpgradeOffer Card;
	Sim.Choose(0, Card);
	Sim.DropChoices();
	TestTrue(TEXT("Doeden fjerner valgene, men ikke nivaaene"), !Sim.IsChoosing() && Sim.GetWaiting() == 0 && Sim.GetTaken(Card.Card) == Card.GetLevels());
	Sim.Reset(7);
	TestTrue(TEXT("Ny runde starter uten kort"), !Sim.IsChoosing() && Sim.GetTaken(Card.Card) == 0);
	TestEqual(TEXT("og uten virkning"), Sim.GetFactors().Damage, 1.f);
	Sim.AddLevels(1);
	TestTrue(TEXT("Samme froe gir samme kort"), Sim.GetOffer() == First);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUpgradeFactorTest, "Hordespill.Powerups.SterkereForHvertNivaa", UpgradeTest::Flags)
bool FUpgradeFactorTest::RunTest(const FString&)
{
	FUpgradeSim Sim;
	Sim.Reset(3);
	UpgradeTest::TakeFirst(Sim, UpgradeTest::NumLeveled * UpgradeRules::MaxLevel);
	const FUpgradeFactors Full = Sim.GetFactors();
	// Alle settene er ogsaa fulle her, se CardSets.h.
	TestEqual(TEXT("Power"), Full.Damage, 2.f * SetRules::Damage, 0.001f);
	TestEqual(TEXT("Tempo"), Full.AttackSpeed, 1.6f * SetRules::AttackSpeed, 0.001f);
	TestEqual(TEXT("Reach"), Full.Area, 1.75f, 0.001f);
	TestEqual(TEXT("Swift"), Full.MoveSpeed, 1.4f, 0.001f);
	TestEqual(TEXT("Magnet"), Full.PickupRadius, 2.5f, 0.001f);
	TestEqual(TEXT("Vitality"), Full.MaxHealth, 2.f * SetRules::MaxHealth, 0.001f);
	TestEqual(TEXT("Potency"), Full.EffectStrength, 2.25f, 0.001f);

	FUpgradeSim One;
	One.Reset(3);
	UpgradeTest::TakeFirst(One, 1);
	const FUpgradeFactors F = One.GetFactors();
	const int32 Changed = (F.Damage > 1.f) + (F.AttackSpeed > 1.f) + (F.Area > 1.f) + (F.MoveSpeed > 1.f) + (F.PickupRadius > 1.f) + (F.MaxHealth > 1.f) + (F.EffectStrength > 1.f);
	TestEqual(TEXT("Ett kort endrer en ting"), Changed, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUpgradeCardTest, "Hordespill.Powerups.KorteneFoelgerElementet", UpgradeTest::Flags)
bool FUpgradeCardTest::RunTest(const FString&)
{
	TSet<FString> Names;
	for (int32 Index = 0; Index < static_cast<int32>(EHordeUpgrade::Count); ++Index)
	{
		const FMenyKort Card = UHordeUpgrades::MakeCard(static_cast<EHordeUpgrade>(Index), EHordeElement::Fire, 2);
		TestTrue(TEXT("Navn og tekst er fylt ut"), !Card.Name.IsEmpty() && Card.Text.Contains(TEXT("%")));
		TestEqual(TEXT("Nivaaet foelger med"), Card.Level, 2);
		Names.Add(Card.Name);
	}
	TestTrue(TEXT("Teksten viser alt kortet gir"), UHordeUpgrades::MakeCard(EHordeUpgrade::Power, EHordeElement::Fire, 0, 3).Text.Contains(TEXT("60%")));
	TestEqual(TEXT("Alle navnene er ulike"), Names.Num(), static_cast<int32>(EHordeUpgrade::Count));
	const FString Fire = UHordeUpgrades::MakeCard(EHordeUpgrade::Potency, EHordeElement::Fire, 0).Text;
	const FString Sound = UHordeUpgrades::MakeCard(EHordeUpgrade::Potency, EHordeElement::Sound, 0).Text;
	const FString Bloom = UHordeUpgrades::MakeCard(EHordeUpgrade::Potency, EHordeElement::Bloom, 0).Text;
	const FString Water = UHordeUpgrades::MakeCard(EHordeUpgrade::Potency, EHordeElement::Water, 0).Text;
	const FString Time = UHordeUpgrades::MakeCard(EHordeUpgrade::Potency, EHordeElement::Time, 0).Text;
	const FString Gravity = UHordeUpgrades::MakeCard(EHordeUpgrade::Potency, EHordeElement::Gravity, 0).Text;
	const FString Magnetism = UHordeUpgrades::MakeCard(EHordeUpgrade::Potency, EHordeElement::Magnetism, 0).Text;
	const FString Ink = UHordeUpgrades::MakeCard(EHordeUpgrade::Potency, EHordeElement::Ink, 0).Text;
	TestTrue(TEXT("Ink har sin tekst"), Ink.Contains(TEXT("Inked")));
	TestTrue(TEXT("Hvert element har sin tekst"), Fire.Contains(TEXT("Burning")) && Sound.Contains(TEXT("Resonance")) && Bloom.Contains(TEXT("Roots")) && Water.Contains(TEXT("Soaked")) && Time.Contains(TEXT("Echoes")) && Gravity.Contains(TEXT("Crushed")) && Magnetism.Contains(TEXT("Magnetized")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSecondElementCardTest, "Hordespill.Powerups.KortetViserElementNummerTo", UpgradeTest::Flags)
bool FSecondElementCardTest::RunTest(const FString&)
{
	for (const EHordeElement Own : { EHordeElement::Fire, EHordeElement::Sound, EHordeElement::Bloom, EHordeElement::Water })
	{
		const TArray<EHordeElement> Choices = UHordeUpgrades::GetSecondChoices(Own);
		TestTrue(TEXT("Aldri sitt eget element"), Choices.Num() >= 2 && !Choices.Contains(Own));
		for (const EHordeElement Element : Choices)
		{
			const FMenyKort Card = UHordeUpgrades::MakeElementCard(Element);
			TestTrue(TEXT("Navn, tegn og tekst"), !Card.Name.IsEmpty() && Card.Icon == FName(Card.Name) && Card.MaxLevel == 1);
		}
	}
	TestTrue(TEXT("Teksten sier hvilken effekt"), UHordeUpgrades::MakeElementCard(EHordeElement::Bloom).Text.Contains(TEXT("Rooted")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUpgradeMagnetTest, "Hordespill.Powerups.MagnetHenterLengerUnna", UpgradeTest::Flags)
bool FUpgradeMagnetTest::RunTest(const FString&)
{
	for (const float Factor : { 1.f, 1.6f })
	{
		FPickupSim Sim;
		Sim.Drop(EPickupType::Exp, FVector2f(0.f, 0.f), 1);
		TArray<FPickup> Collected;
		const FVector2f Far(2500.f, 2500.f);
		for (int32 Frame = 0; Frame < 60; ++Frame) { Sim.Step(1.f / 60.f, Far, true, Collected); }
		const FVector2f Player = Sim.GetItems()[0].Position + FVector2f(FPickupSim::GetRules(EPickupType::Exp).AttractRadius * 1.3f, 0.f);
		for (int32 Frame = 0; Frame < 120; ++Frame) { Sim.Step(1.f / 60.f, Player, true, Collected, Factor); }
		TestEqual(TEXT("Bare Magnet naar saa langt"), Collected.Num(), Factor > 1.f ? 1 : 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUpgradeChordTest, "Hordespill.Powerups.TempoOgReachPaaLydringene", UpgradeTest::Flags)
bool FUpgradeChordTest::RunTest(const FString&)
{
	for (const float Fps : { 7.f, 60.f, 144.f })
	{
		for (const float Speed : { 1.f, 1.12f, 1.6f })
		{
			FBeatClock Clock;
			FChordRhythm Rhythm;
			int32 Rings = 0;
			bool bAgeOk = true;
			const float Seconds = Clock.GetBeatLength() * 100.25f;
			const int32 Frames = FMath::RoundToInt32(Seconds * Fps);
			for (int32 Frame = 0; Frame < Frames; ++Frame)
			{
				Clock.Advance(Seconds / Frames);
				Rhythm.Advance(Clock, Speed, [&](int32, float Age) { ++Rings; bAgeOk &= Age >= 0.f && Age <= Seconds / Frames + 0.001f; });
			}
			TestTrue(FString::Printf(TEXT("%.2f ved %.0f FPS: %d ringer"), Speed, Fps, Rings), FMath::Abs(Rings - 100.f * Speed) <= 1.5f);
			TestTrue(TEXT("Hver ring spilles i bildet den faller i"), bAgeOk);
		}
	}
	FChordSim Sim;
	Sim.Play(FVector2f(0.f, 0.f), 0, Sim.GetReachTime(), 1.5f);
	TestEqual(TEXT("Reach gjoer ringen stoerre"), Sim.GetRadius(Sim.GetRings()[0]), Sim.GetSettings().MaxRadius * 1.5f, 0.1f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUpgradeStarsTest, "Hordespill.Powerups.FemStjernerKommerSenestPaaDetTiende", UpgradeTest::Flags)
bool FUpgradeStarsTest::RunTest(const FString&)
{
	int32 Counts[3] = {};
	int32 Guaranteed = 0;
	for (int32 Seed = 1; Seed <= 400; ++Seed)
	{
		FUpgradeSim Sim;
		Sim.Reset(Seed);
		Sim.AddLevels(1);
		for (const FUpgradeOffer& Entry : Sim.GetOffer()) { ++Counts[Entry.Stars - 3]; }
		int32 Dry = 0;
		while (!UpgradeTest::HasFive(Sim.GetOffer()) && Dry < 50)
		{
			++Dry;
			// Tar det kortet med faerrest nivaaer, saa det alltid er plass til fem stjerner.
			int32 Least = 0;
			for (int32 Index = 1; Index < Sim.GetOffer().Num(); ++Index)
			{
				if (Sim.GetTaken(Sim.GetOffer()[Index].Card) < Sim.GetTaken(Sim.GetOffer()[Least].Card)) { Least = Index; }
			}
			FUpgradeOffer Card;
			Sim.Choose(Least, Card);
			Sim.AddLevels(1);
		}
		if (!TestTrue(TEXT("Hoeyst ni tilbud paa rad uten"), Dry < UpgradeRules::FiveStarsBy)) { return false; }
		Guaranteed += Dry == UpgradeRules::FiveStarsBy - 1 ? 1 : 0;
	}
	TestTrue(TEXT("Garantien har vaert i bruk"), Guaranteed > 0);
	const float Total = 1200.f;
	TestEqual(TEXT("Andel 4 stjerner i foerste tilbud"), Counts[1] / Total, UpgradeRules::FourStars, 0.05f);
	TestEqual(TEXT("Andel 5 stjerner i foerste tilbud"), Counts[2] / Total, UpgradeRules::FiveStars, 0.03f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUpgradeGrantTest, "Hordespill.Powerups.KisteGirRiktigAntall", UpgradeTest::Flags)
bool FUpgradeGrantTest::RunTest(const FString&)
{
	auto Sum = [](const FUpgradeSim& Sim)
	{
		int32 Levels = 0;
		for (int32 Index = 0; Index < UpgradeTest::NumLeveled; ++Index) { Levels += Sim.GetTaken(static_cast<EHordeUpgrade>(Index)); }
		return Levels;
	};
	int32 WithMore = 0;
	for (int32 Seed = 1; Seed <= 200; ++Seed)
	{
		FUpgradeSim Sim;
		Sim.Reset(Seed);
		const TArray<FUpgradeOffer> Gifts = Sim.GrantRandom(5);
		TestEqual(TEXT("Fem i kisten"), Gifts.Num(), 5);
		TestFalse(TEXT("Kisten gir ikke noe valg"), Sim.IsChoosing());
		int32 Levels = 0;
		for (int32 Index = 0; Index < Gifts.Num(); ++Index)
		{
			Levels += Gifts[Index].GetLevels();
			TestTrue(TEXT("3 til 5 stjerner"), Gifts[Index].Stars >= 3 && Gifts[Index].Stars <= 5);
			for (int32 Other = 0; Other < Index; ++Other) { TestTrue(TEXT("Fem ulike kort"), Gifts[Other].Card != Gifts[Index].Card); }
		}
		TestEqual(TEXT("Nivaaene foelger stjernene"), Sum(Sim), Levels);
		WithMore += Levels > 5 ? 1 : 0;
	}
	// 1 - 0,75^5 = 76 % av kistene med fem.
	TestTrue(TEXT("Stjernene er med"), WithMore > 120 && WithMore < 185);

	FUpgradeSim Sim;
	Sim.Reset(11);
	const int32 Total = UpgradeTest::NumLeveled * UpgradeRules::MaxLevel;
	const TArray<FUpgradeOffer> Rest = Sim.GrantRandom(Total + 2);
	TestEqual(TEXT("Taket holdes"), Sum(Sim), Total);
	for (int32 Index = 0; Index < UpgradeTest::NumLeveled; ++Index) { TestEqual(TEXT("Hvert kort paa topp"), Sim.GetTaken(static_cast<EHordeUpgrade>(Index)), UpgradeRules::MaxLevel); }
	TestTrue(TEXT("Resten er liv"), Sim.GetTaken(EHordeUpgrade::Mend) >= 2 && Rest.Last().Card == EHordeUpgrade::Mend);
	TestEqual(TEXT("Null gir ingenting"), Sim.GrantRandom(0).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUpgradeAttackTest, "Hordespill.Powerups.KortOgVaapenVirkerPaaAlleAngrepene", UpgradeTest::Flags)
bool FUpgradeAttackTest::RunTest(const FString&)
{
	FUpgradeFactors Cards;
	Cards.Damage = 1.4f;
	Cards.AttackSpeed = 1.24f;
	Cards.Area = 1.3f;
	FHordeWeaponStats Weapon;
	Weapon.Damage = 1.5f;
	Weapon.AttackSpeed = 1.1f;
	Weapon.Area = 1.2f;
	const FUpgradeFactors Both = UHordeUpgrades::WithWeapon(Cards, Weapon);

	auto CountSweeps = [](const FSlashSettings& Settings)
	{
		FSlashSim Slash;
		Slash.Reset();
		int32 Sweeps = 0;
		for (int32 Frame = 0; Frame < 60 * 60; ++Frame)
		{
			Sweeps += Slash.TickTrigger(1.f / 60.f, true, FVector2f(1.f, 0.f), Settings) ? 1 : 0;
			Slash.Advance(1.f / 60.f);
		}
		return Sweeps;
	};
	for (const FSlashSettings& Plain : { SlashNumbers::GetArc(EHordeElement::Fire), SlashNumbers::GetArc(EHordeElement::Sound), SlashNumbers::GetArc(EHordeElement::Bloom), SlashNumbers::GetReap(), SlashNumbers::GetKick() })
	{
		const FSlashSettings Strong = SlashNumbers::WithFactors(Plain, Both);
		TestEqual(TEXT("Sveip: skaden er kort ganger vaapen, en gang"), Strong.Damage, Plain.Damage * 1.4f * 1.5f, 0.01f);
		TestEqual(TEXT("Sveip: rekkevidden er kort ganger vaapen, en gang"), Strong.Radius, Plain.Radius * 1.3f * 1.2f, 0.1f);
		TestEqual(TEXT("Sveip: flere sveip i minuttet"), CountSweeps(Strong) / static_cast<float>(CountSweeps(Plain)), 1.24f * 1.1f, 0.03f);
		// Rett foran, like innenfor den nye rekkevidden og utenfor den gamle.
		const FVector2f Far(Plain.Radius * 1.5f, 0.f);
		FSlashSim Slash;
		Slash.Reset();
		Slash.TickTrigger(1.f, true, FVector2f(1.f, 0.f), Plain);
		TestFalse(TEXT("Sveip: naar ikke dit uten kort"), Slash.IsInArc(Far, 0.f) && Far.Size() <= Slash.GetSwing().Radius);
		Slash.Reset();
		Slash.TickTrigger(1.f, true, FVector2f(1.f, 0.f), Strong);
		TestTrue(TEXT("Sveip: naar dit med kort"), Slash.IsInArc(Far, 0.f) && Far.Size() <= Slash.GetSwing().Radius);
	}
	const FChordSim Chord;
	TestEqual(TEXT("Power Chord: skaden er kort ganger vaapen, en gang"), Chord.GetDamage(Both), Chord.GetSettings().Damage * 1.4f * 1.5f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUpgradeUsefulTest, "Hordespill.Powerups.SkadeOgRoetterHarNoeAaSiForAlleSveip", UpgradeTest::Flags)
bool FUpgradeUsefulTest::RunTest(const FString&)
{
	// Dreper et sveip alt uten kort, er Power og Potency uten virkning.
	FUpgradeFactors One;
	One.Damage += UpgradeRules::Power;
	for (const FSlashSettings& Sweep : { SlashNumbers::GetArc(EHordeElement::Fire), SlashNumbers::GetArc(EHordeElement::Sound), SlashNumbers::GetArc(EHordeElement::Bloom), SlashNumbers::GetReap() })
	{
		TestTrue(TEXT("Fienden overlever et sveip, ogsaa med ett kort"), SlashNumbers::WithFactors(Sweep, One).Damage < Hordespill::EnemyHealth);
	}
	return true;
}

#endif
