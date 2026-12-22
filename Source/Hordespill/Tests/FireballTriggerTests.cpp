#include "../FireballSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballTriggerHitchTest, "Hordespill.Ildkule.NyttMaalEtterHakk",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FFireballTriggerHitchTest::RunTest(const FString& Parameters)
{
	FFireballSettings Settings;
	Settings.Interval = 0.5f;
	FFireballSim Sim(Settings);
	TestFalse(TEXT("Venter uten maal"), Sim.TickTrigger(1.f, false));
	TestTrue(TEXT("Skyter straks ved nytt maal"), Sim.TickTrigger(0.75f, true));
	TestFalse(TEXT("Ikke dobbeltskudd"), Sim.TickTrigger(0.001f, true));
	TestFalse(TEXT("Venter hele intervallet"), Sim.TickTrigger(0.4f, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballTriggerCarryTest, "Hordespill.Ildkule.UjevneTidssteg",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FFireballTriggerCarryTest::RunTest(const FString& Parameters)
{
	FFireballSettings Settings;
	Settings.Interval = 0.5f;
	FFireballSim Sim(Settings);
	TestTrue(TEXT("Foerste skudd"), Sim.TickTrigger(0.f, true));
	TestFalse(TEXT("Fortsatt nedkjoeling"), Sim.TickTrigger(0.375f, true));
	TestTrue(TEXT("Andre skudd med 0.125 s til overs"), Sim.TickTrigger(0.25f, true));
	TestFalse(TEXT("Ikke for tidlig"), Sim.TickTrigger(0.25f, true));
	TestTrue(TEXT("Tredje skudd etter totalt ett sekund"), Sim.TickTrigger(0.125f, true));
	return true;
}

#endif
