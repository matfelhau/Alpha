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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLandskapPathEdgeTest, "Hordespill.Landskap.StienHarTydeligKant", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLandskapPathEdgeTest::RunTest(const FString&)
{
	constexpr float Step = 5.f;
	float Narrowest = 10000.f;
	float Widest = 0.f;
	float Blurred = 0.f;
	int32 Rows = 0;
	for (float X = -Hordespill::ArenaHalfSize; X <= Hordespill::ArenaHalfSize; X += 40.f)
	{
		float Width = 0.f;
		for (float Y = -Hordespill::ArenaHalfSize; Y <= Hordespill::ArenaHalfSize; Y += Step)
		{
			const float Value = Landskap::Path(X, Y);
			Width += Value >= 0.5f ? Step : 0.f;
			Blurred += Value > 0.f && Value < 1.f ? Step : 0.f;
		}
		Narrowest = FMath::Min(Narrowest, Width);
		Widest = FMath::Max(Widest, Width);
		++Rows;
	}
	TestTrue(FString::Printf(TEXT("aldri borte, smalest %.0f cm"), Narrowest), Narrowest > 150.f);
	TestTrue(FString::Printf(TEXT("ujevn, men ikke bred, %.0f cm"), Widest), Widest > Narrowest + 40.f && Widest < 560.f);
	TestTrue(FString::Printf(TEXT("kantene er skarpe, uklart i %.0f cm"), Blurred / Rows), Blurred / Rows < 80.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLandskapStonesTest, "Hordespill.Landskap.SteineneLiggerVedStien", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLandskapStonesTest::RunTest(const FString&)
{
	const TArray<Landskap::FPathStone> Stones = Landskap::GetPathStones();
	int32 Pebbles = 0;
	for (const Landskap::FPathStone& Stone : Stones)
	{
		TestTrue(TEXT("kjent modell"), Stone.Kind >= 0 && Stone.Kind < 3 && Stone.Scale > 0.f);
		if (Stone.bPebble)
		{
			++Pebbles;
			TestTrue(TEXT("smaasteinene ligger paa stien"), Landskap::Path(Stone.Place.X, Stone.Place.Y) >= 1.f && Stone.Scale < 0.15f);
			continue;
		}
		TestTrue(TEXT("ikke foran figuren i menyen"), !(Stone.Place.X > -1000.f && Stone.Place.X < 400.f && FMath::Abs(Stone.Place.Y) < 300.f));
	}
	TestTrue(FString::Printf(TEXT("passe mange, %d og %d"), Stones.Num(), Pebbles), Pebbles > 10 && Stones.Num() - Pebbles > 10 && Stones.Num() < 200);
	const TArray<Landskap::FPathStone> Again = Landskap::GetPathStones();
	TestTrue(TEXT("de samme hver gang"), Again.Num() == Stones.Num() && Again.Last().Place == Stones.Last().Place);
	return true;
}

#endif
