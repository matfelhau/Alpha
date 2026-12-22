#include "HordespillTypes.h"
#include "LandskapActor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLandskapFlatTest, "Hordespill.Landskap.SlagfeltetErFlatt", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLandskapFlatTest::RunTest(const FString&)
{
	// Figurer, fiender og ildkuler regner med at bakken er Z = 0 overalt der man kan gaa.
	float Highest = 0.f;
	for (float X = -Hordespill::ArenaHalfSize; X <= Hordespill::ArenaHalfSize; X += 100.f)
	{
		for (float Y = -Hordespill::ArenaHalfSize; Y <= Hordespill::ArenaHalfSize; Y += 100.f)
		{
			Highest = FMath::Max(Highest, FMath::Abs(Landskap::Height(X, Y)));
		}
	}
	TestEqual(TEXT("hoeyeste punkt paa slagfeltet"), Highest, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLandskapEdgeTest, "Hordespill.Landskap.KantenErJevnOgKameraetFritt", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLandskapEdgeTest::RunTest(const FString&)
{
	float Steepest = 0.f;
	float HighestBehind = 0.f;
	// Langs sidene, der hoeyden dempes mot kameraet.
	for (float X = -9000.f; X <= 9000.f; X += 50.f)
	{
		for (const float Y : { -7000.f, -4500.f, 4500.f, 7000.f })
		{
			Steepest = FMath::Max(Steepest, FMath::Abs(Landskap::Height(X + 50.f, Y) - Landskap::Height(X, Y)));
		}
	}
	for (float Along = -9000.f; Along <= 9000.f; Along += 150.f)
	{
		for (float Out = 0.f; Out < 9000.f; Out += 50.f)
		{
			const float X = Hordespill::ArenaHalfSize + Out;
			Steepest = FMath::Max(Steepest, FMath::Abs(Landskap::Height(X + 50.f, Along) - Landskap::Height(X, Along)));
			// Kameraet kan staa omtrent 1500 cm bak kanten, 1500 cm over bakken.
			if (Out < 2000.f) { HighestBehind = FMath::Max(HighestBehind, Landskap::Height(-X, Along)); }
		}
	}
	TestTrue(FString::Printf(TEXT("ingen stup, bratteste steg %.1f cm paa 50 cm"), Steepest), Steepest < 50.f);
	TestTrue(FString::Printf(TEXT("bakken bak kameraet er lav, %.0f cm"), HighestBehind), HighestBehind < 600.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLandskapPathTest, "Hordespill.Landskap.StienGaarTversOver", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLandskapPathTest::RunTest(const FString&)
{
	for (float X = -Hordespill::ArenaHalfSize; X <= Hordespill::ArenaHalfSize; X += 500.f)
	{
		float Best = 0.f;
		int32 OnPath = 0;
		for (float Y = -Hordespill::ArenaHalfSize; Y <= Hordespill::ArenaHalfSize; Y += 20.f)
		{
			const float Value = Landskap::Path(X, Y);
			TestTrue(TEXT("mellom 0 og 1"), Value >= 0.f && Value <= 1.f);
			Best = FMath::Max(Best, Value);
			OnPath += Value > 0.f ? 1 : 0;
		}
		TestEqual(TEXT("stien finnes"), Best, 1.f);
		TestTrue(TEXT("det meste er gress"), OnPath * 20.f < 700.f);
	}
	return true;
}

#endif
