#include "../Awakening/AwakeningRules.h"
#include "../HordeRoster.h"
#include "../HordeSim.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AwakeningTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Player(0.f, 2500.f);

	FHordeAwakening With(bool FHordeAwakening::* Which)
	{
		FHordeAwakening Awakening;
		Awakening.*Which = true;
		return Awakening;
	}

	/** To i naerheten av hverandre, og en langt unna. */
	void Fill(FHordeSim& Sim)
	{
		Sim.AddEnemy(FVector2f(0.f, -1500.f));
		Sim.AddEnemy(FVector2f(150.f, -1500.f));
		Sim.AddEnemy(FVector2f(1500.f, -1500.f));
	}

	bool Hit(FHordeSim& Sim, int32 Index, float Damage, EHordeEffect Effect = EHordeEffect::None)
	{
		return Sim.HitOne(Index, FVector2f(1.f, 0.f), Damage, 0.f, Effect, EHordeDamage::Basic);
	}

	void Run(FHordeSim& Sim, float Seconds)
	{
		const int32 Frames = FMath::RoundToInt(Seconds * 60.f);
		for (int32 Index = 0; Index < Frames; ++Index) { Sim.Step(1.f / 60.f, Player, true); }
	}

	int32 CountWith(const FHordeSim& Sim, EHordeEffect Effect)
	{
		int32 Count = 0;
		for (int32 Index = 0; Index < Sim.Num(); ++Index) { Count += Sim.IsAlive(Index) && Sim.HasEffect(Index, Effect) ? 1 : 0; }
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAwakeningRulesTest, "Hordespill.Awakening.LaasesOppMedRunder", AwakeningTest::Flags)
bool FAwakeningRulesTest::RunTest(const FString& Parameters)
{
	using namespace AwakeningRules;
	auto Sound = [](int32 Count) { return [Count](EHordeElement Element) { return Element == EHordeElement::Sound ? Count : 0; }; };
	TestEqual(TEXT("Aurora har tre"), GetRows(TEXT("aurora")).Num(), 3);
	TestEqual(TEXT("De andre venter"), GetRows(TEXT("lyric")).Num(), 0);
	TestFalse(TEXT("En runde for lite"), Get(TEXT("aurora"), Sound(RunsNeeded - 1)).bFourthBeat);
	const FHordeAwakening Now = Get(TEXT("aurora"), Sound(RunsNeeded));
	TestTrue(TEXT("Nok runder"), Now.bFourthBeat);
	TestFalse(TEXT("Bare det elementet"), Now.bKindredFlame || Now.bBurstBloom);
	TestFalse(TEXT("Bare den figuren"), Get(TEXT("lyric"), Sound(RunsNeeded)).bFourthBeat);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKindredFlameTest, "Hordespill.Awakening.FlammenHopperTilDenNaermeste", AwakeningTest::Flags)
bool FKindredFlameTest::RunTest(const FString& Parameters)
{
	using namespace AwakeningTest;
	auto Burn = [this](bool bAwake)
	{
		FHordeSim Sim(1);
		if (bAwake) { Sim.SetAwakening(With(&FHordeAwakening::bKindredFlame)); }
		Fill(Sim);
		TestTrue(TEXT("Doer"), Hit(Sim, 0, 100.f, EHordeEffect::Burning));
		Run(Sim, 0.1f);
		TestEqual(TEXT("Hoppet kan tegnes"), Sim.GetLeaps().Num(), bAwake ? 1 : 0);
		return CountWith(Sim, EHordeEffect::Burning);
	};
	TestEqual(TEXT("Uten: ingen"), Burn(false), 0);
	TestEqual(TEXT("Med: bare den naermeste, ikke den langt unna"), Burn(true), 1);

	// Ogsaa naar det er brannen selv som dreper, helt paa slutten.
	FHordeSim Sim(1);
	Sim.SetAwakening(With(&FHordeAwakening::bKindredFlame));
	Fill(Sim);
	Hit(Sim, 0, 20.f - ElementEffects::BurnPerSecond * ElementEffects::BurnTime + 0.01f, EHordeEffect::Burning);
	Run(Sim, ElementEffects::BurnTime + 0.1f);
	TestEqual(TEXT("Doede av brannen"), Sim.GetKillCount(), 1);
	TestEqual(TEXT("Og tente den neste"), CountWith(Sim, EHordeEffect::Burning), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFourthBeatTest, "Hordespill.Awakening.BoelgenKommerPaaFjerdeTreff", AwakeningTest::Flags)
bool FFourthBeatTest::RunTest(const FString& Parameters)
{
	using namespace AwakeningTest;
	auto WavesAfter = [](bool bAwake, int32 Hits)
	{
		FHordeSim Sim(1);
		if (bAwake) { Sim.SetAwakening(With(&FHordeAwakening::bFourthBeat)); }
		Fill(Sim);
		for (int32 Count = 0; Count < Hits; ++Count) { Hit(Sim, 0, 0.f, EHordeEffect::Resonance); }
		Run(Sim, 0.1f);
		return Sim.GetWaves().Num();
	};
	TestEqual(TEXT("Uten: ikke paa fire"), WavesAfter(false, 4), 0);
	TestEqual(TEXT("Uten: paa fem"), WavesAfter(false, 5), 1);
	TestEqual(TEXT("Med: ikke paa tre"), WavesAfter(true, 3), 0);
	TestEqual(TEXT("Med: paa fire"), WavesAfter(true, 4), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBurstBloomTest, "Hordespill.Awakening.RotfestedeSprekker", AwakeningTest::Flags)
bool FBurstBloomTest::RunTest(const FString& Parameters)
{
	using namespace AwakeningTest;
	auto Lost = [](bool bAwake, bool bRooted)
	{
		FHordeSim Sim(1);
		if (bAwake) { Sim.SetAwakening(With(&FHordeAwakening::bBurstBloom)); }
		Fill(Sim);
		Hit(Sim, 0, 100.f, bRooted ? EHordeEffect::Rooted : EHordeEffect::None);
		Run(Sim, 0.5f);
		float Sum = 0.f;
		for (int32 Index = 0; Index < Sim.Num(); ++Index) { Sum += Sim.GetState(Index).MaxHealth - Sim.GetState(Index).Health; }
		return Sum;
	};
	TestEqual(TEXT("Uten: ingen skade"), Lost(false, true), 0.f);
	TestEqual(TEXT("Ikke rotfestet: ingen skade"), Lost(true, false), 0.f);
	TestEqual(TEXT("Med: bare den som staar naer"), Lost(true, true), AwakeningRules::BurstDamage, 0.001f);

	// En tett, rotfestet horde: vakten holder, saa en kjede ikke tar alle paa en gang.
	FHordeSim Sim(1);
	Sim.SetAwakening(With(&FHordeAwakening::bBurstBloom));
	Sim.SetPopulation(1000, Player);
	for (int32 Index = 0; Index < Sim.Num(); ++Index) { Sim.ApplyEffect(Index, EHordeEffect::Rooted); }
	for (int32 Index = 0; Index < 50; ++Index) { Hit(Sim, Index, 100.f); }
	Run(Sim, 0.2f);
	TestEqual(TEXT("Ett smell dreper ikke friske fiender"), Sim.GetAliveCount(), 950);

	Sim.Reset(2);
	TestTrue(TEXT("Reset beholder Awakeningen til neste runde"), Sim.GetAwakening().bBurstBloom);
	return true;
}

#endif
