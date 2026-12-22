#include "../Evner/PetalSim.h"
#include "../HordeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PetalTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Origin(0.f, 0.f);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPetalRingTest, "Hordespill.Blader.RingenTrefferHverEnGang", PetalTest::Flags)
bool FPetalRingTest::RunTest(const FString&)
{
	using namespace PetalTest;
	for (const int32 Fps : { 10, 30, 60, 240 })
	{
		FHordeSim Horde(1);
		// En ring av fiender, saa de staar baade ved bladene og mellom dem.
		constexpr int32 Count = 24;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float Angle = UE_TWO_PI * Index / Count;
			Horde.AddEnemy(FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * 200.f);
		}
		Horde.AddEnemy(FVector2f(900.f, 0.f));
		FPetalRingSim Rings;
		int32 Hits = 0;
		Rings.Launch(1.f);
		for (int32 Frame = 0; Frame < Fps; ++Frame)
		{
			Rings.Step(1.f / Fps, [&](FPetalRingSim::FWave& Wave, float Reach)
			{
				Horde.HitInCircle(Origin, Reach, 0.1f, 0.f, EHordeEffect::Rooted, Wave.Struck,
					[&](const FVector2f& Offset, float EnemyRadius) { return Rings.Hits(Wave, Offset, EnemyRadius); }, [&Hits](const FHordeSimHit&) { ++Hits; }, EHordeDamage::Basic);
			});
		}
		int32 Struck = 0;
		for (int32 Index = 0; Index < Count; ++Index) { Struck += Horde.HasEffect(Index, EHordeEffect::Rooted) ? 1 : 0; }
		TestTrue(TEXT("Treffer mange av dem rundt henne"), Struck >= Count / 2);
		TestEqual(TEXT("En gang hver"), Hits, Struck);
		TestFalse(TEXT("Den langt unna gaar fri"), Horde.HasEffect(Count, EHordeEffect::Rooted));
		TestEqual(TEXT("Boelgen er over"), Rings.GetWaves().Num(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPetalPaceTest, "Hordespill.Blader.TaktenErLikVedAlleBildefrekvenser", PetalTest::Flags)
bool FPetalPaceTest::RunTest(const FString&)
{
	auto Launches = [](int32 Fps, float AttackSpeed, bool bTarget)
	{
		FPetalRingSim Rings;
		int32 Count = 0;
		for (int32 Frame = 0; Frame < Fps * 30; ++Frame) { Count += Rings.TickTrigger(1.f / Fps, bTarget, AttackSpeed) ? 1 : 0; }
		return Count;
	};
	const int32 Usual = Launches(60, 1.f, true);
	TestTrue(TEXT("Omtrent en i sekundet"), Usual >= 29 && Usual <= 31);
	TestTrue(TEXT("Lik ved 30 og 240"), FMath::Abs(Launches(30, 1.f, true) - Usual) <= 1 && FMath::Abs(Launches(240, 1.f, true) - Usual) <= 1);
	TestTrue(TEXT("Tempo gir flere"), Launches(60, 1.5f, true) > Usual + 10);
	TestEqual(TEXT("Ingen uten fiender"), Launches(60, 1.f, false), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPetalGardenTest, "Hordespill.Blader.SafeGardenLegerInneOgHolderFastVedKanten", PetalTest::Flags)
bool FPetalGardenTest::RunTest(const FString&)
{
	using namespace PetalTest;
	const FSafeGardenSettings Settings;
	for (const int32 Fps : { 30, 60, 144 })
	{
		FFlowerSim Flowers;
		FSafeGardenSim Garden;
		Garden.Begin(Origin, 1.f, Flowers);
		TestEqual(TEXT("Planter langs kanten"), Flowers.GetStandingCount(), Settings.Flowers);
		TestTrue(TEXT("Paa kanten"), Garden.IsAtEdge(FVector2f(Settings.Radius, 0.f), 40.f));
		TestFalse(TEXT("Ikke i midten"), Garden.IsAtEdge(Origin, 40.f));
		float Inside = 0.f;
		int32 Strikes = 0;
		for (int32 Frame = 0; Frame < Fps * 8; ++Frame) { Inside += Garden.Step(1.f / Fps, Origin, [&Strikes]() { ++Strikes; }); }
		TestEqual(TEXT("Leger like mye ved alle bildefrekvenser"), Inside, Settings.Heal * Settings.Time, 0.1f);
		TestTrue(TEXT("Slaar i fast takt"), Strikes >= 11 && Strikes <= 13);
		TestFalse(TEXT("Visner"), Garden.IsActive());

		Garden.Begin(Origin, 1.f, Flowers);
		float Outside = 0.f;
		for (int32 Frame = 0; Frame < Fps * 8; ++Frame) { Outside += Garden.Step(1.f / Fps, FVector2f(Settings.Radius + 50.f, 0.f), []() {}); }
		TestEqual(TEXT("Leger ikke utenfor"), Outside, 0.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPetalStormTest, "Hordespill.Blader.GoldenHourTarHeleHagenOgFeier", PetalTest::Flags)
bool FPetalStormTest::RunTest(const FString&)
{
	using namespace PetalTest;
	FFlowerSim Flowers;
	FGoldenHourSim Storm;
	TestFalse(TEXT("Ingenting uten blomster"), Storm.Begin(Origin, Flowers));
	Flowers.Plant(FVector2f(100.f, 0.f));
	TestTrue(TEXT("En er nok"), Storm.Begin(Origin, Flowers));
	const float Weak = Storm.GetDamage();
	const float Narrow = Storm.GetRadius();
	Storm.Reset();
	for (int32 Index = 0; Index < 100; ++Index) { Flowers.Plant(FVector2f(120.f * (Index % 10), 120.f * (Index / 10))); }
	TestTrue(TEXT("Starter"), Storm.Begin(Origin, Flowers));
	TestEqual(TEXT("Hele hagen er med"), Flowers.GetStandingCount(), 0);
	TestTrue(TEXT("Flere blomster gir en sterkere storm"), Storm.GetDamage() > Weak && Storm.GetRadius() > Narrow);
	const FVector2f Target(1200.f, 0.f);
	int32 Strikes = 0;
	float Farthest = 0.f;
	for (int32 Frame = 0; Frame < 60 * 5; ++Frame)
	{
		Storm.Step(1.f / 60.f, &Target, [&Strikes]() { ++Strikes; });
		if (Storm.IsActive()) { Farthest = FMath::Max(Farthest, Storm.GetCenter().X); }
	}
	TestTrue(TEXT("Feier bort til fiendene"), Farthest > 1000.f);
	TestTrue(TEXT("Slaar i fast takt"), Strikes >= 13 && Strikes <= 14);
	TestFalse(TEXT("Over"), Storm.IsActive());
	return true;
}

#endif
