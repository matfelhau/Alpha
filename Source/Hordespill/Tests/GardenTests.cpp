#include "../Evner/GardenSim.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GardenTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f FarAway(2900.f, 2900.f);

	/** Slik AGardenManager gjoer det: skade, og en blomst for hvert drap som skal ha en. */
	void PlantDeaths(FHordeSim& Horde, FFlowerSim& Garden)
	{
		for (const FHordeDeath& Death : Horde.GetDeaths())
		{
			if (Death.bFlower) { Garden.Plant(Death.Position); }
		}
		Horde.ClearDeaths();
	}

	void Burst(FHordeSim& Horde, FFlowerSim& Garden, const FVector2f& Flower, TBitArray<>& Struck, const FHarvestSettings& Settings)
	{
		Horde.HitInCircle(Flower, Settings.Radius, Settings.Damage, Settings.Knockback, EHordeEffect::None, Struck, [](const FHordeSimHit&) {}, EHordeDamage::Burst);
		PlantDeaths(Horde, Garden);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOvergrowthRootTest, "Hordespill.Hage.OvergrowthHolderFienderFast", GardenTest::Flags)
bool FOvergrowthRootTest::RunTest(const FString&)
{
	using namespace GardenTest;
	const FOvergrowthSettings Settings;
	float Reference = 0.f;
	for (const int32 Fps : { 300, 30, 60, 144 })
	{
		FHordeSim Horde(1);
		// Midt i mellom blomstene, og langt unna.
		Horde.AddEnemy(FVector2f(120.f, 0.f), EHordeKind::Thornback);
		Horde.AddEnemy(FVector2f(2500.f, 0.f));
		FFlowerSim Garden;
		FOvergrowthSim Overgrowth;
		Overgrowth.Begin(FVector2f(0.f, 0.f), Garden);
		TestEqual(TEXT("Virker uten hage fra foer"), Garden.GetStandingCount(), Settings.Flowers);
		bool bRooted = false;
		bool bOther = false;
		for (int32 Frame = 0; Frame < Fps * 5; ++Frame)
		{
			Horde.Step(1.f / Fps, FVector2f(0.f, 0.f), true);
			Overgrowth.Step(1.f / Fps, Garden, [&](const FVector2f& Flower, float Radius)
			{
				Horde.HitTrail(Flower, Flower, Radius, Settings.Damage, Settings.Interval, EHordeEffect::Rooted);
			});
			bRooted |= Horde.HasEffect(0, EHordeEffect::Rooted);
			if (Frame < Fps) { bOther |= Horde.HasEffect(1, EHordeEffect::Rooted); }
		}
		TestTrue(TEXT("Holdt fast"), bRooted);
		TestFalse(TEXT("Den langt unna gaar fritt"), bOther);
		TestFalse(TEXT("Hagen slutter aa gripe"), Overgrowth.IsGrowing());
		const float Done = static_cast<float>(Horde.GetDamageDone(EHordeDamage::Trail));
		if (Fps == 300) { Reference = Done; }
		// Ett treff per halve sekund for hver av de to, uansett hvor mange blomster som overlapper.
		TestTrue(FString::Printf(TEXT("Lik skade ved %d FPS (%.0f mot %.0f)"), Fps, Done, Reference), FMath::Abs(Done - Reference) <= 2.f * Settings.Damage);
		TestTrue(TEXT("Overlapp gir ikke mer skade"), Done <= 2.f * 8.f * Settings.Damage);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOvergrowthCapTest, "Hordespill.Hage.TaketHoldesMensHagenVokser", GardenTest::Flags)
bool FOvergrowthCapTest::RunTest(const FString&)
{
	FFlowerSim Garden;
	for (int32 Index = 0; Index < FFlowerSim::MaxStanding; ++Index) { Garden.Plant(FVector2f(-2900.f + Index * 25.f, 1000.f)); }
	Garden.Step(1.f);
	const int32 Oldest = Garden.GetFlowers()[0].Id;
	FOvergrowthSim Overgrowth;
	// I hjoernet: ingen blomst utenfor arenaen.
	Overgrowth.Begin(FVector2f(2960.f, -2960.f), Garden);
	TestEqual(TEXT("Fortsatt hoeyst 200"), Garden.GetStandingCount(), FFlowerSim::MaxStanding);
	TestTrue(TEXT("Den eldste visner foerst"), Garden.GetFlowers()[0].Id == Oldest && Garden.GetFlowers()[0].IsWilting());
	TestFalse(TEXT("Den ellevte staar"), Garden.GetFlowers()[FOvergrowthSettings().Flowers].IsWilting());
	int32 Strikes = 0;
	// Strike planter nye blomster, som naar fiendene doer. Det skal verken krasje eller gi flere slag i samme bilde.
	Overgrowth.Step(1.f / 60.f, Garden, [&](const FVector2f& Flower, float) { ++Strikes; Garden.Plant(Flower); });
	TestEqual(TEXT("Hver staaende blomst slaar en gang"), Strikes, FFlowerSim::MaxStanding);
	TestEqual(TEXT("Taket holdes ogsaa da"), Garden.GetStandingCount(), FFlowerSim::MaxStanding);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHarvestChainTest, "Hordespill.Hage.HarvestSprengerAlleIKjede", GardenTest::Flags)
bool FHarvestChainTest::RunTest(const FString&)
{
	const FHarvestSettings Settings;
	const FVector2f Player(-100.f, 0.f);
	TArray<TArray<float>> Orders;
	for (const int32 Fps : { 30, 300 })
	{
		FFlowerSim Garden;
		// En rekke bort fra spilleren, og en helt alene.
		for (const float X : { 600.f, 0.f, 300.f, 150.f, 450.f }) { Garden.Plant(FVector2f(X, 0.f)); }
		Garden.Plant(FVector2f(0.f, 2800.f));
		FHarvestSim Harvest;
		TestTrue(TEXT("Starter"), Harvest.Begin(Player, Garden));
		TArray<float>& Order = Orders.AddDefaulted_GetRef();
		int32 First = 0;
		for (int32 Frame = 0; Frame < FMath::CeilToInt(Settings.MaxTime * Fps) + 1; ++Frame)
		{
			Harvest.Step(1.f / Fps, Garden, [&](const FVector2f& Flower, TBitArray<>&) { Order.Add(Flower.X + Flower.Y); });
			if (Order.Num() > 0 && First == 0) { First = Order.Num(); }
		}
		TestTrue(TEXT("Ikke alle i samme bilde"), First < 6);
		TestFalse(TEXT("Ferdig innen fristen"), Harvest.IsRunning());
		TestEqual(TEXT("Hagen er tom"), Garden.GetStandingCount(), 0);
		TestEqual(TEXT("Ingen ligger igjen"), Garden.GetFlowers().Num(), 0);
	}
	TestTrue(TEXT("Naermest foerst, og videre fra blomst til blomst"), Orders[0] == TArray<float>({ 0.f, 150.f, 300.f, 450.f, 600.f, 2800.f }));
	TestTrue(TEXT("Samme rekkefoelge ved alle bildefrekvenser"), Orders[0] == Orders[1]);
	FFlowerSim Empty;
	FHarvestSim Nothing;
	TestFalse(TEXT("Uten blomster skjer ingenting"), Nothing.Begin(Player, Empty) || Nothing.IsRunning());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHarvestDamageTest, "Hordespill.Hage.TettHageHarTakPaaSkaden", GardenTest::Flags)
bool FHarvestDamageTest::RunTest(const FString&)
{
	using namespace GardenTest;
	const FHarvestSettings Settings;
	FHordeSim Horde(1);
	Horde.AddEnemy(FVector2f(0.f, 0.f), EHordeKind::Bellwether);
	FFlowerSim Garden;
	for (int32 Index = 0; Index < 60; ++Index) { Garden.Plant(FVector2f(0.f, 0.f)); }
	FHarvestSim Harvest;
	Harvest.Begin(FarAway, Garden);
	for (int32 Frame = 0; Frame < 120; ++Frame) { Harvest.Step(1.f / 60.f, Garden, [&](const FVector2f& Flower, TBitArray<>& Struck) { Burst(Horde, Garden, Flower, Struck, Settings); }); }
	TestEqual(TEXT("Hoeyst tre treff"), static_cast<float>(Horde.GetDamageDone(EHordeDamage::Burst)), FHarvestSettings::MaxHits * Settings.Damage);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHarvestSeedTest, "Hordespill.Hage.NyeBlomsterSprengesIkkeISammeKjede", GardenTest::Flags)
bool FHarvestSeedTest::RunTest(const FString&)
{
	using namespace GardenTest;
	const FHarvestSettings Settings;
	for (const bool bRooted : { false, true })
	{
		FHordeSim Horde(1);
		for (int32 Index = 0; Index < 10; ++Index) { Horde.AddEnemy(FVector2f(Index * 90.f, 60.f)); }
		if (bRooted)
		{
			for (int32 Index = 0; Index < Horde.Num(); ++Index) { Horde.ApplyEffect(Index, EHordeEffect::Rooted); }
		}
		FFlowerSim Garden;
		for (int32 Index = 0; Index < 20; ++Index) { Garden.Plant(FVector2f(Index * 50.f, 0.f)); }
		FHarvestSim Harvest;
		Harvest.Begin(FVector2f(0.f, 0.f), Garden);
		int32 Bursts = 0;
		for (int32 Frame = 0; Frame < 200; ++Frame) { Harvest.Step(1.f / 60.f, Garden, [&](const FVector2f& Flower, TBitArray<>& Struck) { ++Bursts; Burst(Horde, Garden, Flower, Struck, Settings); }); }
		TestEqual(TEXT("Bare de som sto da den startet"), Bursts, 20);
		TestEqual(TEXT("Alle fiendene doede"), Horde.GetKillCount(), 10);
		TestEqual(TEXT("Bare de som sto fast, blir til nye blomster"), Garden.GetStandingCount(), bRooted ? 10 : 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGardenSpeedTest, "Hordespill.Hage.FullHageOgFullHordeErRask", GardenTest::Flags)
bool FGardenSpeedTest::RunTest(const FString&)
{
	const FOvergrowthSettings Settings;
	FHordeSim Horde(1);
	Horde.SetPopulation(1500, FVector2f(0.f, 0.f));
	FFlowerSim Garden;
	FRandomStream Random(4);
	for (int32 Index = 0; Index < FFlowerSim::MaxStanding; ++Index) { Garden.Plant(FVector2f(Random.FRandRange(-900.f, 900.f), Random.FRandRange(-900.f, 900.f))); }
	FHarvestSim Harvest;
	double Worst = 0.0;
	for (int32 Try = 0; Try < 5; ++Try)
	{
		FOvergrowthSim Overgrowth;
		Overgrowth.Begin(FVector2f(0.f, 0.f), Garden);
		const double Start = FPlatformTime::Seconds();
		// Verste bilde: hele hagen griper, og kjeden regnes ut.
		Overgrowth.Step(1.f, Garden, [&](const FVector2f& Flower, float Radius) { Horde.HitTrail(Flower, Flower, Radius, 0.f, Settings.Interval, EHordeEffect::Rooted); });
		Harvest.Begin(FVector2f(0.f, 0.f), Garden);
		Worst = FMath::Max(Worst, FPlatformTime::Seconds() - Start);
	}
	// Romslig, saa en travel maskin ikke gir roed test. Vanlig er godt under ett millisekund.
	TestTrue(FString::Printf(TEXT("Under 8 ms (%.2f ms)"), Worst * 1000.0), Worst < 0.008);
	return true;
}

#endif
