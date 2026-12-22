#include "../AbilitySim.h"
#include "../ChordSim.h"
#include "../Evner/AbilityRepeats.h"
#include "../Upgrades/SpecialCards.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AbilityRepeatTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUseCounterTest, "Hordespill.Evnekort.AnnenhverOgHverTredje", AbilityRepeatTest::Flags)
bool FUseCounterTest::RunTest(const FString&)
{
	FUseCounter Uses;
	for (int32 Use = 0; Use < 5; ++Use) { TestFalse(TEXT("Aldri uten kort"), Uses.Count(0)); }
	for (const int32 Every : { SpecialRules::TwiceEvery, SpecialRules::HelperTwiceEvery })
	{
		FUseCounter Counter;
		for (int32 Use = 1; Use <= 12; ++Use) { TestTrue(TEXT("Akkurat hver saa mange gang"), Counter.Count(Every) == (Use % Every == 0)); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityRepeatTest, "Hordespill.Evnekort.EnGangTilEtterLitt", AbilityRepeatTest::Flags)
bool FAbilityRepeatTest::RunTest(const FString&)
{
	for (const int32 Fps : { 10, 60, 240 })
	{
		TAbilityRepeats<int32> Repeats;
		Repeats.Add(1, SpecialRules::TwiceDelay);
		Repeats.Add(2, SpecialRules::TwiceDelay);
		TArray<int32> Done;
		int32 First = 0;
		for (int32 Frame = 1; Frame <= Fps * 2; ++Frame)
		{
			Repeats.Step(1.f / Fps, [&](const int32& Entry) { Done.Add(Entry); });
			if (Done.Num() > 0 && First == 0) { First = Frame; }
		}
		TestTrue(TEXT("En gang hver, i rekkefoelge"), Done.Num() == 2 && Done[0] == 1 && Done[1] == 2);
		TestTrue(TEXT("Etter ventetiden"), FMath::Abs(static_cast<float>(First) / Fps - SpecialRules::TwiceDelay) <= 1.01f / Fps);
		TestEqual(TEXT("Ingen venter lenger"), Repeats.Num(), 0);
	}
	TAbilityRepeats<int32> Repeats;
	Repeats.Add(1, SpecialRules::TwiceDelay);
	Repeats.Reset();
	int32 Uses = 0;
	Repeats.Step(5.f, [&](const int32&) { ++Uses; });
	TestEqual(TEXT("Foelger ikke med til neste runde"), Uses, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilitySoonerTest, "Hordespill.Evnekort.RaskereKlar", AbilityRepeatTest::Flags)
bool FAbilitySoonerTest::RunTest(const FString&)
{
	FAbilityCooldown Cooldown{ 12.f, 0.f };
	Cooldown.TryUse();
	Cooldown.Shorten(SpecialRules::SoonerWait);
	TestEqual(TEXT("Bare denne gangen"), Cooldown.Left, 12.f * SpecialRules::SoonerWait, 1.e-3f);
	Cooldown.Step(20.f);
	TestTrue(TEXT("Neste er like lang som foer"), Cooldown.TryUse() && Cooldown.Left == 12.f);
	Cooldown.Shorten(1.f);
	TestEqual(TEXT("Uten kort er alt som foer"), Cooldown.Left, 12.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FExtraRingTest, "Hordespill.Evnekort.EnRingTilMedHalvStyrke", AbilityRepeatTest::Flags)
bool FExtraRingTest::RunTest(const FString&)
{
	FChordSim Sim;
	Sim.PlayTogether(FVector2f(0.f, 0.f), 1, 1.f, EHordeDamage::Burst, SpecialRules::TwiceDamage);
	TestTrue(TEXT("En ring"), Sim.GetRings().Num() == 1 && Sim.GetRings()[0].Power == SpecialRules::TwiceDamage && Sim.GetRings()[0].Source == EHordeDamage::Burst);
	TestFalse(TEXT("Encore husker den ikke, saa den vokser ikke"), Sim.CanEncore());
	return true;
}

#endif
