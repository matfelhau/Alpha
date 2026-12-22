#include "../Evner/AbilityMoments.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AbilityMomentTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FName Drop(TEXT("Drop"));
	const FName Encore(TEXT("Encore"));

	void Run(FAbilityMoments& Moments, float Seconds, int32 Fps = 100)
	{
		const int32 Frames = FMath::RoundToInt32(Seconds * Fps);
		for (int32 Frame = 0; Frame < Frames; ++Frame) { Moments.Step(1.f / Fps); }
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityNameTest, "Hordespill.Evneoeyeblikk.NavnetGlimterKort", AbilityMomentTest::Flags)
bool FAbilityNameTest::RunTest(const FString&)
{
	using namespace AbilityMomentTest;
	FAbilityMoments Moments;
	Run(Moments, 1.f);
	TestEqual(TEXT("Ingenting foer en evne er brukt"), Moments.GetNameShown(), 0.f);
	Moments.Use(Drop, false, true);
	Run(Moments, 0.2f);
	TestTrue(TEXT("Helt synlig med en gang"), Moments.GetNameShown() == 1.f && Moments.GetAbility() == Drop);
	TestEqual(TEXT("Q stopper ikke horden"), Moments.GetTimeScale(), 1.f);
	Run(Moments, 1.f);
	TestEqual(TEXT("Borte etter et drygt sekund"), Moments.GetNameShown(), 0.f);

	// Drop brukes paa hvert slag. Navnet skal ikke staa og blinke.
	for (int32 Beat = 0; Beat < 20; ++Beat)
	{
		Moments.Use(Drop, false, true);
		Run(Moments, 0.5f);
		TestEqual(TEXT("Samme evne om igjen viser ikke navnet"), Moments.GetNameShown(), 0.f);
	}
	TestEqual(TEXT("Fortsatt bare en gang"), Moments.GetCount(), 1);
	Run(Moments, AbilityMomentRules::NameRest);
	Moments.Use(Drop, false, true);
	TestEqual(TEXT("Igjen etter en pause"), Moments.GetCount(), 2);
	Moments.Use(Encore, false, true);
	TestTrue(TEXT("En annen evne vises med en gang"), Moments.GetCount() == 3 && Moments.GetAbility() == Encore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityCloseUpTest, "Hordespill.Evneoeyeblikk.HordenStaarStilleBakNaerbildet", AbilityMomentTest::Flags)
bool FAbilityCloseUpTest::RunTest(const FString&)
{
	using namespace AbilityMomentTest;
	for (const int32 Fps : { 20, 60, 240 })
	{
		FAbilityMoments Moments;
		Moments.Use(Encore, true, true);
		float Covered = 0.f;
		float Slowed = 0.f;
		for (int32 Frame = 0; Frame < Fps * 2; ++Frame)
		{
			// Det viktigste: ingenting faar bevege seg bak noe som dekker det.
			if (Moments.GetCloseUp() > 0.f) { TestEqual(TEXT("Stille mens horden er dekket"), Moments.GetTimeScale(), AbilityMomentRules::FrozenScale); }
			TestTrue(TEXT("Navnet staar i naerbildet, ikke to steder"), Moments.GetNameShown() == 0.f);
			Covered += Moments.IsCloseUp() ? 1.f / Fps : 0.f;
			Slowed += Moments.GetTimeScale() < 1.f ? 1.f / Fps : 0.f;
			Moments.Step(1.f / Fps);
		}
		TestTrue(TEXT("Et halvt sekund"), FMath::Abs(Covered - 0.5f) <= 1.01f / Fps);
		TestTrue(TEXT("Farten er tilbake rett etter"), Slowed <= 0.7f + 1.01f / Fps && Moments.GetTimeScale() == 1.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityCloseUpBlockedTest, "Hordespill.Evneoeyeblikk.BareNavnetNaarNoeAnnetFyllerSkjermen", AbilityMomentTest::Flags)
bool FAbilityCloseUpBlockedTest::RunTest(const FString&)
{
	using namespace AbilityMomentTest;
	FAbilityMoments Moments;
	Moments.Use(Encore, true, false);
	Run(Moments, 0.2f);
	TestTrue(TEXT("Navnet, men ikke naerbildet"), Moments.GetNameShown() == 1.f && !Moments.IsCloseUp() && Moments.GetTimeScale() == 1.f);
	Moments.Use(Encore, true, true);
	Run(Moments, 0.2f);
	TestTrue(TEXT("Den sterkeste viser naerbildet hver gang"), Moments.IsCloseUp() && Moments.GetNameShown() == 0.f);
	Moments.Use(Drop, false, true);
	TestTrue(TEXT("Q rett etter gir farten tilbake"), !Moments.IsCloseUp() && Moments.GetTimeScale() == 1.f);
	Moments.Use(Encore, true, true);
	Moments.Reset();
	TestTrue(TEXT("Ny runde begynner i vanlig fart"), Moments.GetTimeScale() == 1.f && Moments.GetCloseUp() == 0.f && Moments.GetCount() == 0);
	return true;
}

#endif
