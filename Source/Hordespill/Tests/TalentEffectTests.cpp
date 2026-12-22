#include "../AbilitySim.h"
#include "../ChordSim.h"
#include "../Evner/DropSim.h"
#include "../Evner/GardenSim.h"
#include "../HordeSim.h"
#include "../SlashSim.h"
#include "../Talents/TalentEffects.h"
#include "../Talents/TalentSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TalentEffectTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Origin(0.f, 0.f);

	/** Skaden til evnen paa et nivaa, delt paa skaden uten talent. */
	template <typename SettingsType, typename ApplyType, typename ReadType>
	float Share(int32 Level, ApplyType Apply, ReadType Read)
	{
		SettingsType Settings;
		const float Before = Read(Settings);
		Apply(Settings, Level);
		return Read(Settings) / Before;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTalentDamageTest, "Hordespill.Talents.AlleEvnerFaarSkaden", TalentEffectTest::Flags)
bool FTalentDamageTest::RunTest(const FString&)
{
	using namespace TalentEffects;
	using TalentEffectTest::Share;
	for (int32 Level = 1; Level <= TalentRules::MaxLevel; ++Level)
	{
		const float Wanted = TalentRules::GetDamage(Level);
		TestEqual(TEXT("Radiant Arc"), Share<FSlashSettings>(Level, ApplyArc, [](const FSlashSettings& On) { return On.Damage; }), Wanted, 0.001f);
		TestEqual(TEXT("Reap"), Share<FSlashSettings>(Level, ApplyReap, [](const FSlashSettings& On) { return On.Damage; }), Wanted, 0.001f);
		TestEqual(TEXT("Trail"), Share<FTrailSettings>(Level, ApplyTrail, [](const FTrailSettings& On) { return On.Damage; }), Wanted, 0.001f);
		TestEqual(TEXT("Burst"), Share<FBurstSettings>(Level, ApplyBurst, [](const FBurstSettings& On) { return On.Damage; }), Wanted, 0.001f);
		TestEqual(TEXT("Burst paa merkede"), Share<FBurstSettings>(Level, ApplyBurst, [](const FBurstSettings& On) { return On.Bonus; }), Wanted, 0.001f);
		TestEqual(TEXT("Power Chord"), Share<FChordSettings>(Level, ApplyChord, [](const FChordSettings& On) { return On.Damage; }), Wanted, 0.001f);
		TestEqual(TEXT("Drop"), Share<FDropSettings>(Level, ApplyDrop, [](const FDropSettings& On) { return On.ChainDamage; }), Wanted, 0.001f);
		TestEqual(TEXT("Encore"), Share<FChordSettings>(Level, ApplyEncore, [](const FChordSettings& On) { return On.EncorePower; }), Wanted, 0.001f);
		TestEqual(TEXT("Overgrowth"), Share<FOvergrowthSettings>(Level, ApplyOvergrowth, [](const FOvergrowthSettings& On) { return On.Damage; }), Wanted, 0.001f);
		TestEqual(TEXT("Harvest"), Share<FHarvestSettings>(Level, ApplyHarvest, [](const FHarvestSettings& On) { return On.Damage; }), Wanted, 0.001f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTalentSweepTest, "Hordespill.Talents.Sveipene", TalentEffectTest::Flags)
bool FTalentSweepTest::RunTest(const FString&)
{
	/** Hvilke av de ti foerste sveipene som gaar hele veien rundt. */
	auto FullOnes = [](const FSlashSettings& Settings)
	{
		FSlashSim Sim;
		Sim.Reset();
		TArray<int32> Full;
		for (int32 Number = 1; Number <= 10; ++Number)
		{
			Sim.TickTrigger(Settings.Interval, true, FVector2f(1.f, 0.f), Settings);
			if (Sim.IsInArc(FVector2f(-200.f, 0.f), 1.f)) { Full.Add(Number); }
		}
		return Full;
	};
	FSlashSettings Arc;
	TalentEffects::ApplyArc(Arc, 4);
	TestTrue(TEXT("Nivaa 3 naar lenger"), Arc.Radius > FSlashSettings().Radius);
	TestEqual(TEXT("Ingen hele ringer foer nivaa 5"), FullOnes(Arc).Num(), 0);
	Arc = FSlashSettings();
	TalentEffects::ApplyArc(Arc, 5);
	TestTrue(TEXT("Hvert tredje gaar rundt"), FullOnes(Arc) == TArray<int32>({ 3, 6, 9 }));

	FSlashSettings Reap = SlashNumbers::GetReap();
	TalentEffects::ApplyReap(Reap, 4);
	TestTrue(TEXT("Nivaa 3 er bredere"), Reap.Arc > SlashNumbers::GetReap().Arc && Reap.Arc < 360.f);
	TestEqual(TEXT("Ikke rundt ennaa"), FullOnes(Reap).Num(), 0);
	Reap = SlashNumbers::GetReap();
	TalentEffects::ApplyReap(Reap, 5);
	TestTrue(TEXT("Hvert femte gaar rundt"), FullOnes(Reap) == TArray<int32>({ 5, 10 }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTalentTrailTest, "Hordespill.Talents.SporetFoelgerEtter", TalentEffectTest::Flags)
bool FTalentTrailTest::RunTest(const FString&)
{
	using namespace TalentEffectTest;
	const FVector2f Enemy(300.f, 0.f);
	auto Run = [&Enemy](int32 Level, int32 Fps)
	{
		FTrailSettings Settings;
		TalentEffects::ApplyTrail(Settings, Level);
		FTrailSim Trail;
		Trail.SetSettings(Settings);
		Trail.Begin(Origin);
		for (int32 Frame = 0; Frame < Fps * 5; ++Frame)
		{
			Trail.Follow(1.f / Fps, [&Enemy](const FVector2f&, FVector2f& Out) { Out = Enemy; return true; });
			Trail.Step(1.f / Fps, Origin, [](const FVector2f&, const FVector2f&) {});
		}
		return Trail;
	};
	TestEqual(TEXT("Uten talent er det borte etter fem sekunder, bortsett fra slutten"), Run(1, 60).GetPoints().Num(), 1);
	const FTrailSim Longer = Run(3, 60);
	TestEqual(TEXT("Nivaa 3 varer lenger"), Longer.GetPoints().Num(), 2);
	TestEqual(TEXT("men ligger stille"), Longer.GetPoints()[0].Position.X, 0.f);
	for (const int32 Fps : { 30, 144 })
	{
		const FTrailSim Moving = Run(5, Fps);
		TestEqual(TEXT("Nivaa 5 flyter mot fienden, men ikke lenger enn det skal"), Moving.GetPoints()[0].Position.X, TalentEffects::TrailDrift, 1.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTalentChordTest, "Hordespill.Talents.RingeneOgEncore", TalentEffectTest::Flags)
bool FTalentChordTest::RunTest(const FString&)
{
	using namespace TalentEffectTest;
	FChordSettings Settings;
	TalentEffects::ApplyChord(Settings, 5);
	TalentEffects::ApplyEncore(Settings, 5);
	TestTrue(TEXT("Ringen naar lenger"), Settings.MaxRadius > FChordSettings().MaxRadius);
	FChordSim Chord(Settings);
	for (int32 Beat = 1; Beat <= 8; ++Beat)
	{
		const int32 Before = Chord.GetRings().Num();
		Chord.Play(Origin, Beat, 0.f);
		Chord.PlayDouble(0.f);
		TestEqual(TEXT("Bare hvert fjerde slag er dobbelt"), Chord.GetRings().Num() - Before, Beat % 4 == 0 ? 2 : 1);
	}
	TestFalse(TEXT("Den andre kommer litt etter"), FChordSim::HasStarted(Chord.GetRings().Last()));
	TestEqual(TEXT("To ringer til i Encore"), Chord.Encore(), FChordSettings().EncoreRings + 2);
	TestEqual(TEXT("Encore er sterkere"), Chord.GetRings().Last().Power, TalentRules::GetDamage(5), 0.001f);

	FAbilityCooldown Cooldown{ 10.f };
	Cooldown.Uses = Settings.EncoreUses;
	TestTrue(TEXT("To ganger paa rad"), Cooldown.TryUse() && Cooldown.GetUsesLeft() == 1 && Cooldown.TryUse());
	TestFalse(TEXT("men ikke tre"), Cooldown.TryUse());
	TestEqual(TEXT("Ingen igjen"), Cooldown.GetUsesLeft(), 0);
	Cooldown.Step(9.9f);
	TestFalse(TEXT("En lades om gangen"), Cooldown.IsReady());
	Cooldown.Step(0.2f);
	TestTrue(TEXT("En er klar"), Cooldown.IsReady() && Cooldown.GetUsesLeft() == 1);
	Cooldown.Step(10.f);
	TestEqual(TEXT("Begge er klare"), Cooldown.GetUsesLeft(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTalentDropTest, "Hordespill.Talents.DropTaalerEnBom", TalentEffectTest::Flags)
bool FTalentDropTest::RunTest(const FString&)
{
	struct FPlayer
	{
		FBeatClock Clock;
		FDropSim Drop;
		void Wait(float Seconds)
		{
			for (int32 Frame = FMath::RoundToInt32(Seconds * 100.f); Frame > 0; --Frame)
			{
				Clock.Advance(0.01f);
				Drop.Step(0.01f, Clock);
			}
		}
		/** Venter til neste slag og trykker like etter det. */
		void Hit()
		{
			Wait(Clock.GetTimeToNext() + 0.02f);
			Drop.Press(Clock);
		}
	};
	FDropSettings Settings;
	TalentEffects::ApplyDrop(Settings, 3);

	FPlayer Late;
	Late.Clock.Reset();
	Late.Drop.SetSettings(Settings);
	for (int32 Hit = 0; Hit < 3; ++Hit) { Late.Hit(); }
	TestEqual(TEXT("Tre paa rad"), Late.Drop.GetChain(), 3);
	Late.Wait(Late.Clock.GetTimeToNext() + 0.2f);
	TestEqual(TEXT("Ett slag uten trykk er tilgitt"), Late.Drop.GetChain(), 3);
	TestTrue(TEXT("For sent paa det samme slaget er samme bom"), Late.Drop.Press(Late.Clock) == EDropPress::Forgiven);
	Late.Hit();
	TestEqual(TEXT("Kjeden fortsetter"), Late.Drop.GetChain(), 4);
	Late.Wait(Late.Clock.GetTimeToNext() + 0.2f);
	TestEqual(TEXT("Et treff gir en ny sjanse"), Late.Drop.GetChain(), 4);
	Late.Wait(0.55f);
	TestEqual(TEXT("To bom paa rad bryter den"), Late.Drop.GetChain(), 0);

	FPlayer Early;
	Early.Clock.Reset();
	Early.Drop.SetSettings(Settings);
	for (int32 Hit = 0; Hit < 3; ++Hit) { Early.Hit(); }
	Early.Wait(Early.Clock.GetTimeToNext() - 0.2f);
	TestTrue(TEXT("For tidlig"), Early.Drop.Press(Early.Clock) == EDropPress::Forgiven);
	Early.Wait(0.4f);
	TestEqual(TEXT("Trykket og slaget er en bom, ikke to"), Early.Drop.GetChain(), 3);

	TalentEffects::ApplyDrop(Settings, 5);
	FPlayer Full;
	Full.Clock.Reset();
	Full.Drop.SetSettings(Settings);
	for (int32 Hit = 0; Hit < Settings.MaxChain - 1; ++Hit) { Full.Hit(); }
	TestEqual(TEXT("Stopper ingen foer kjeden er full"), Full.Drop.GetStop(), 0.f);
	Full.Hit();
	TestTrue(TEXT("Full kjede stopper dem, men kortere enn et slag"), Full.Drop.GetStop() > 0.f && Full.Drop.GetStop() < Full.Clock.GetBeatLength());

	FHordeSim Horde(1);
	Horde.AddEnemy(FVector2f(100.f, 0.f));
	Horde.AddEnemy(FVector2f(0.f, 100.f), EHordeKind::Bellwether);
	Horde.Stop(0, 0.3f);
	Horde.Stop(1, 0.3f);
	TestEqual(TEXT("Fienden stopper"), Horde.GetState(0).Stun, 0.3f);
	TestEqual(TEXT("Bossen gjoer ikke"), Horde.GetState(1).Stun, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTalentGardenTest, "Hordespill.Talents.HagenOgHarvest", TalentEffectTest::Flags)
bool FTalentGardenTest::RunTest(const FString&)
{
	using namespace TalentEffectTest;
	FOvergrowthSettings Vines;
	TalentEffects::ApplyOvergrowth(Vines, 5);
	FFlowerSim Garden;
	FOvergrowthSim Growing;
	Growing.SetSettings(Vines);
	Growing.Begin(Origin, Garden);
	const int32 Planted = FOvergrowthSettings().Flowers + 5;
	TestEqual(TEXT("Fem blomster til"), Garden.GetStandingCount(), Planted);

	FHarvestSettings Harvesting;
	TalentEffects::ApplyHarvest(Harvesting, 5);
	TestTrue(TEXT("Naar lenger"), Harvesting.Radius > FHarvestSettings().Radius);
	FHarvestSim Chain;
	Chain.SetSettings(Harvesting);
	Chain.Begin(Origin, Garden);
	int32 Bursts = 0;
	for (int32 Frame = 0; Frame < 200; ++Frame) { Chain.Step(0.01f, Garden, [&Bursts](const FVector2f&, TBitArray<>&) { ++Bursts; }); }
	TestEqual(TEXT("Alle gaar av en gang"), Bursts, Planted);
	TestEqual(TEXT("Hver tredje vokser opp igjen"), Garden.GetStandingCount(), Planted / 3);

	auto DamageTo = [&Vines](bool bRooted, float Factor)
	{
		FHordeSim Horde(1);
		Horde.AddEnemy(FVector2f(100.f, 0.f));
		Horde.SetRootedDamage(Factor);
		if (bRooted) { Horde.ApplyEffect(0, EHordeEffect::Rooted); }
		Horde.HitBurst(Origin, 300.f, 4.f, 0.f, 0.f, EHordeEffect::None);
		return Hordespill::EnemyHealth - Horde.GetState(0).Health;
	};
	TestEqual(TEXT("De som staar fast, tar mer"), DamageTo(true, Vines.RootedDamage), 4.f * Vines.RootedDamage, 0.001f);
	TestEqual(TEXT("De andre tar det samme"), DamageTo(false, Vines.RootedDamage), 4.f, 0.001f);
	TestEqual(TEXT("Uten talentet er alt som foer"), DamageTo(true, 1.f), 4.f, 0.001f);
	return true;
}

#endif
