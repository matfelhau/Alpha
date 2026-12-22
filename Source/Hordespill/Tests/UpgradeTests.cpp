#include "../ChordSim.h"
#include "../HordeRoster.h"
#include "../Meny/MenyActor.h"
#include "../PickupSim.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace UpgradeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr int32 NumLeveled = static_cast<int32>(EHordeUpgrade::Mend);

	bool AllDifferent(const TArray<EHordeUpgrade>& Offer) { return TSet<EHordeUpgrade>(Offer).Num() == Offer.Num(); }

	/** Tar det foerste kortet til det er tatt Count ganger. */
	void TakeFirst(FUpgradeSim& Sim, int32 Count)
	{
		Sim.AddLevels(Count);
		EHordeUpgrade Card;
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
	EHordeUpgrade Card;
	TestFalse(TEXT("Det finnes ikke et fjerde kort"), Sim.Choose(3, Card));
	TestFalse(TEXT("eller et negativt"), Sim.Choose(-1, Card));
	const EHordeUpgrade Wanted = Sim.GetOffer()[1];
	TestTrue(TEXT("Velger det andre kortet"), Sim.Choose(1, Card) && Card == Wanted);
	TestEqual(TEXT("Kortet har nivaa 1"), Sim.GetTaken(Wanted), 1);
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
		EHordeUpgrade Card;
		for (int32 Pick = 0; Pick < 500 && Sim.IsChoosing(); ++Pick)
		{
			const TArray<EHordeUpgrade>& Offer = Sim.GetOffer();
			if (!TestTrue(TEXT("Alle kortene er ulike"), UpgradeTest::AllDifferent(Offer))) { return false; }
			int32 Open = 0;
			for (int32 Index = 0; Index < UpgradeTest::NumLeveled; ++Index) { Open += Sim.GetTaken(static_cast<EHordeUpgrade>(Index)) < UpgradeRules::MaxLevel ? 1 : 0; }
			if (!TestEqual(TEXT("Mend fyller bare paa naar det mangler kort"), Offer.Contains(EHordeUpgrade::Mend), Open < UpgradeRules::CardsPerOffer)) { return false; }
			if (!TestEqual(TEXT("Antall kort"), Offer.Num(), FMath::Min(Open + 1, UpgradeRules::CardsPerOffer))) { return false; }
			Sim.Choose(0, Card);
		}
		for (int32 Index = 0; Index < UpgradeTest::NumLeveled; ++Index)
		{
			TestEqual(TEXT("Alle kortene naar taket og stopper der"), Sim.GetTaken(static_cast<EHordeUpgrade>(Index)), UpgradeRules::MaxLevel);
		}
		TestEqual(TEXT("Resten ble Mend"), Sim.GetTaken(EHordeUpgrade::Mend), 3);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUpgradeResetTest, "Hordespill.Powerups.DoedOgNyRundeToemmer", UpgradeTest::Flags)
bool FUpgradeResetTest::RunTest(const FString&)
{
	FUpgradeSim Sim;
	Sim.Reset(7);
	Sim.AddLevels(2);
	const TArray<EHordeUpgrade> First = Sim.GetOffer();
	EHordeUpgrade Card;
	Sim.Choose(0, Card);
	Sim.DropChoices();
	TestTrue(TEXT("Doeden fjerner valgene, men ikke nivaaene"), !Sim.IsChoosing() && Sim.GetWaiting() == 0 && Sim.GetTaken(Card) == 1);
	Sim.Reset(7);
	TestTrue(TEXT("Ny runde starter uten kort"), !Sim.IsChoosing() && Sim.GetTaken(Card) == 0);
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
	TestEqual(TEXT("Power"), Full.Damage, 2.f, 0.001f);
	TestEqual(TEXT("Tempo"), Full.AttackSpeed, 1.6f, 0.001f);
	TestEqual(TEXT("Reach"), Full.Area, 1.75f, 0.001f);
	TestEqual(TEXT("Swift"), Full.MoveSpeed, 1.4f, 0.001f);
	TestEqual(TEXT("Magnet"), Full.PickupRadius, 2.5f, 0.001f);
	TestEqual(TEXT("Vitality"), Full.MaxHealth, 2.f, 0.001f);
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
	TestEqual(TEXT("Alle navnene er ulike"), Names.Num(), static_cast<int32>(EHordeUpgrade::Count));
	const FString Fire = UHordeUpgrades::MakeCard(EHordeUpgrade::Potency, EHordeElement::Fire, 0).Text;
	const FString Sound = UHordeUpgrades::MakeCard(EHordeUpgrade::Potency, EHordeElement::Sound, 0).Text;
	const FString Bloom = UHordeUpgrades::MakeCard(EHordeUpgrade::Potency, EHordeElement::Bloom, 0).Text;
	TestTrue(TEXT("Hvert element har sin tekst"), Fire.Contains(TEXT("Burning")) && Sound.Contains(TEXT("Resonance")) && Bloom.Contains(TEXT("Roots")));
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

#endif
