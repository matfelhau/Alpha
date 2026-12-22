#include "../HordeSim.h"
#include "../ReapSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ReapTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Forward(1.f, 0.f);

	FVector2f At(float Degrees, float Distance)
	{
		const float Angle = FMath::DegreesToRadians(Degrees);
		return FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Distance;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReapArcTest, "Hordespill.Juniper.SveipetTrefferBuenEnGang", ReapTest::Flags)
bool FReapArcTest::RunTest(const FString&)
{
	// Buen er 200 grader: 100 til hver side.
	const float Inside[] = { 0.f, 90.f, -90.f };
	const float Outside[] = { 180.f, 130.f, -130.f };
	for (const float Fps : { 5.f, 30.f, 300.f })
	{
		FHordeSim Horde(3);
		for (const float Angle : Inside) { Horde.AddEnemy(ReapTest::At(Angle, 280.f)); }
		for (const float Angle : Outside) { Horde.AddEnemy(ReapTest::At(Angle, 280.f)); }
		Horde.AddEnemy(ReapTest::At(0.f, 600.f));
		FReapSim Reap;
		Reap.Reset();
		TestTrue(TEXT("Slaar naar noen er naer"), Reap.TickTrigger(1.f / Fps, true, ReapTest::Forward));
		int32 Hits = 0;
		for (int32 Frame = 0; Frame < Fps; ++Frame)
		{
			if (!Reap.Advance(1.f / Fps)) { continue; }
			Horde.HitInCircle(FVector2f(0.f, 0.f), Reap.GetSettings().Radius, 1.f, 0.f, Reap.GetStruck(),
				[&Reap](const FVector2f& Offset, float Radius) { return Reap.HasPassed(Offset, Radius); }, [&Hits](const FHordeSimHit&) { ++Hits; });
		}
		TestEqual(FString::Printf(TEXT("Bare de tre i buen ved %.0f FPS"), Fps), Hits, 3);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReapRhythmTest, "Hordespill.Juniper.LikeMangeSveipVedAlleBildefrekvenser", ReapTest::Flags)
bool FReapRhythmTest::RunTest(const FString&)
{
	for (const float Fps : { 20.f, 60.f, 300.f })
	{
		FReapSim Reap;
		Reap.Reset();
		int32 Swings = 0;
		for (int32 Frame = 0; Frame < Fps * 10.f; ++Frame) { Swings += Reap.TickTrigger(1.f / Fps, true, ReapTest::Forward) ? 1 : 0; }
		const int32 Expected = FMath::CeilToInt(10.f / Reap.GetSettings().Interval);
		TestTrue(FString::Printf(TEXT("Riktig antall ved %.0f FPS"), Fps), FMath::Abs(Swings - Expected) <= 1);
	}
	FReapSim Reap;
	Reap.Reset();
	for (int32 Frame = 0; Frame < 600; ++Frame) { TestFalse(TEXT("Slaar ikke i tomme lufta"), Reap.TickTrigger(1.f / 60.f, false, ReapTest::Forward)); }
	TestTrue(TEXT("Klar med en gang noen kommer"), Reap.TickTrigger(1.f / 60.f, true, ReapTest::Forward));
	TestFalse(TEXT("Sparer ikke opp flere"), Reap.TickTrigger(1.f / 60.f, true, ReapTest::Forward));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReapFlowerTest, "Hordespill.Juniper.EldsteBlomstForsvinnerFoerst", ReapTest::Flags)
bool FReapFlowerTest::RunTest(const FString&)
{
	FReapSettings Settings;
	Settings.MaxFlowers = 3;
	FReapSim Reap(Settings);
	Reap.Reset();
	for (int32 Index = 0; Index < 5; ++Index) { Reap.Plant(FVector2f(Index * 100.f, 0.f)); }
	if (!TestEqual(TEXT("Taket holdes"), Reap.GetFlowers().Num(), 3)) { return false; }
	for (int32 Index = 0; Index < 3; ++Index) { TestEqual(TEXT("De nyeste staar igjen"), Reap.GetFlowers()[Index].Position.X, (Index + 2) * 100.f); }
	Reap.Reset();
	TestEqual(TEXT("Ny runde uten blomster"), Reap.GetFlowers().Num(), 0);
	return true;
}

#endif
