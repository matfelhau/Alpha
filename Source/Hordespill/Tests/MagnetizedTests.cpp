#include "../HordeSim.h"
#include "../ScrapSim.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace MagnetTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f FarAway(-2900.f, -2900.f);

	/** Som i HordeManager: horden, skrapet og saa de doede. */
	int32 Run(FHordeSim& Sim, FScrapSim& Scrap, float Seconds, float Fps = 60.f, bool bActive = true)
	{
		int32 Hits = 0;
		const int32 Frames = FMath::RoundToInt(Seconds * Fps);
		for (int32 Index = 0; Index < Frames; ++Index)
		{
			Sim.Step(1.f / Fps, FarAway, bActive);
			Hits += Scrap.Step(1.f / Fps, Sim, bActive);
			for (const FHordeDeath& Death : Sim.GetDeaths())
			{
				if (Death.bScrap) { Scrap.Drop(Death.Position); }
			}
			Sim.ClearDeaths();
		}
		return Hits;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMagnetDeathTest, "Hordespill.Magnetized.BareMagnetiserteEtterlaterSkrap", MagnetTest::Flags)
bool FMagnetDeathTest::RunTest(const FString& Parameters)
{
	using namespace MagnetTest;
	for (const EHordeEffect Effect : { EHordeEffect::Magnetized, EHordeEffect::Burning, EHordeEffect::None })
	{
		FHordeSim Sim(1);
		FScrapSim Scrap;
		Sim.AddEnemy(FVector2f(0.f, 0.f));
		Sim.HitOne(0, FVector2f(1.f, 0.f), 1000.f, 0.f, Effect, EHordeDamage::Basic);
		Run(Sim, Scrap, 0.05f);
		TestEqual(TEXT("Skrap etter drapet"), Scrap.GetPieces().Num(), Effect == EHordeEffect::Magnetized ? MagnetRules::Pieces : 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMagnetScrapTest, "Hordespill.Magnetized.SkrapetFlyrTilDenMagnetiserte", MagnetTest::Flags)
bool FMagnetScrapTest::RunTest(const FString& Parameters)
{
	using namespace MagnetTest;
	for (const float Fps : { 20.f, 60.f, 240.f })
	{
		FHordeSim Sim(1);
		FScrapSim Scrap;
		Sim.AddEnemy(FVector2f(400.f, 0.f));
		// Staar naermere, men er ikke magnetisert.
		Sim.AddEnemy(FVector2f(200.f, 0.f));
		Sim.ApplyEffect(0, EHordeEffect::Magnetized);
		Scrap.Drop(FVector2f(0.f, 0.f));
		const int32 Hits = Run(Sim, Scrap, 2.f, Fps);
		TestEqual(FString::Printf(TEXT("Alt skrapet treffer ved %.0f FPS"), Fps), Hits, MagnetRules::Pieces);
		TestEqual(TEXT("Den magnetiserte tar skaden"), Sim.GetState(0).Health, Hordespill::EnemyHealth - MagnetRules::Pieces * MagnetRules::ScrapDamage, 0.001f);
		TestEqual(TEXT("Den andre er uskadd"), Sim.GetState(1).Health, Hordespill::EnemyHealth);
		TestEqual(TEXT("Skrapet er brukt opp"), Scrap.GetPieces().Num(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMagnetLandingTest, "Hordespill.Magnetized.LandingenErLikForAlleSteg", MagnetTest::Flags)
bool FMagnetLandingTest::RunTest(const FString& Parameters)
{
	auto Fly = [](bool bMagnet, const TArray<float>& Steps)
	{
		FHordeSim Sim(1);
		Sim.AddEnemy(FVector2f(600.f, 0.f));
		if (bMagnet) { Sim.ApplyEffect(0, EHordeEffect::Magnetized); }
		FScrapSim Scrap;
		Scrap.Drop(FVector2f(0.f, 0.f));
		// Fienden staar stille, saa bare skrapet avgjoer.
		for (const float Step : Steps) { Scrap.Step(Step, Sim, true); }
		return Scrap.GetPieces();
	};
	TArray<float> Small;
	for (int32 Index = 0; Index < 180; ++Index) { Small.Add(0.0025f); }
	for (const bool bMagnet : { true, false })
	{
		const TArray<FScrap> Wanted = Fly(bMagnet, Small);
		for (const TArray<float>& Steps : { TArray<float>{ 0.1f, 0.1f, 0.1f, 0.15f }, TArray<float>{ 0.3f, 0.05f, 0.1f }, TArray<float>{ 0.45f } })
		{
			const TArray<FScrap> Got = Fly(bMagnet, Steps);
			if (!TestEqual(TEXT("Alt er i lufta ennaa"), Got.Num(), Wanted.Num())) { return false; }
			for (int32 Index = 0; Index < Got.Num(); ++Index)
			{
				TestTrue(FString::Printf(TEXT("Samme sted med %d steg"), Steps.Num()), FVector2f::DistSquared(Got[Index].Position, Wanted[Index].Position) < 0.25f);
				TestEqual(TEXT("Samme fart"), Got[Index].Speed, Wanted[Index].Speed, 1.f);
			}
		}
	}
	// Akkurat ved landingen har den bare hoppet.
	const TArray<FScrap> Landed = Fly(true, { 0.1f, 0.1f, 0.1f, 0.05f });
	const TArray<FScrap> Alone = Fly(false, { 0.1f, 0.1f, 0.1f, 0.05f });
	for (int32 Index = 0; Index < Landed.Num(); ++Index) { TestTrue(TEXT("Ikke dratt foer den lander"), FVector2f::DistSquared(Landed[Index].Position, Alone[Index].Position) < 0.25f); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMagnetRestTest, "Hordespill.Magnetized.SkrapetLiggerOgForsvinnerUtenMaal", MagnetTest::Flags)
bool FMagnetRestTest::RunTest(const FString& Parameters)
{
	using namespace MagnetTest;
	FHordeSim Sim(1);
	FScrapSim Scrap;
	Sim.AddEnemy(FVector2f(300.f, 0.f));
	Scrap.Drop(FVector2f(0.f, 0.f));
	TestEqual(TEXT("Ingen magnetiserte: ingen treff"), Run(Sim, Scrap, 2.f), 0);
	TestEqual(TEXT("Skrapet ligger"), Scrap.GetPieces().Num(), MagnetRules::Pieces);
	Run(Sim, Scrap, MagnetRules::ScrapLife);
	TestEqual(TEXT("Og er borte til slutt"), Scrap.GetPieces().Num(), 0);

	Sim.ApplyEffect(0, EHordeEffect::Magnetized);
	Scrap.Drop(Sim.GetPosition(0));
	TestEqual(TEXT("Runden er over: ingen skade"), Run(Sim, Scrap, 2.f, 60.f, false), 0);

	for (int32 Index = 0; Index < 500; ++Index) { Scrap.Drop(FVector2f(0.f, 0.f)); }
	TestEqual(TEXT("Taket holder"), Scrap.GetPieces().Num(), FScrapSim::MaxPieces);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMagnetChainTest, "Hordespill.Magnetized.KjedenStopperOgEffektenSlipper", MagnetTest::Flags)
bool FMagnetChainTest::RunTest(const FString& Parameters)
{
	using namespace MagnetTest;
	FHordeSim Sim(1);
	FScrapSim Scrap;
	for (int32 Index = 0; Index < 400; ++Index) { Sim.AddEnemy(FVector2f((Index % 20) * 100.f, (Index / 20) * 100.f)); }
	for (int32 Index = 0; Index < Sim.Num(); ++Index) { Sim.ApplyEffect(Index, EHordeEffect::Magnetized); }
	Sim.HitOne(0, FVector2f(1.f, 0.f), 1000.f, 0.f, EHordeEffect::Magnetized, EHordeDamage::Basic);
	Run(Sim, Scrap, MagnetRules::Time + 0.1f);
	TestTrue(TEXT("Ett drap velter ikke hele horden"), Sim.GetAliveCount() > 350);
	TestFalse(TEXT("Effekten slipper, for skrapet fornyer den ikke"), Sim.HasEffect(0, EHordeEffect::Magnetized));
	TestTrue(TEXT("Ingen magnetiserte igjen aa finne"), Sim.FindNearest(FVector2f(500.f, 500.f), 3000.f, EHordeEffect::Magnetized) == INDEX_NONE);
	TestTrue(TEXT("Men fortsatt noen aa sikte paa"), Sim.FindNearest(FVector2f(500.f, 500.f), 3000.f) != INDEX_NONE);
	return true;
}

#endif
