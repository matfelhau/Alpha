#include "../Evner/EffektForm.h"
#include "../Evner/EffektMesh.h"
#include "../HordeSim.h"
#include "../Meadow/MeadowSim.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace MeadowTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Middle(50.f, 50.f);

	FMeadowSim MakeMeadow(int32 Seed = 1)
	{
		FMeadowSim Sim(Seed);
		Sim.SetGrass([](const FVector2f&) { return true; });
		return Sim;
	}

	void Run(FMeadowSim& Sim, float Seconds, int32 Fps = 60)
	{
		for (int32 Frame = 0; Frame < FMath::RoundToInt32(Seconds * Fps); ++Frame) { Sim.Step(1.f / Fps); }
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowCycleTest, "Hordespill.Eng.GressetBrennerOgKommerTilbake", MeadowTest::Flags)
bool FMeadowCycleTest::RunTest(const FString& Parameters)
{
	using namespace MeadowTest;
	for (const int32 Fps : { 20, 60, 144 })
	{
		FMeadowSim Sim = MakeMeadow();
		const int32 Cell = FMeadowSim::CellAt(Middle);
		TestEqual(TEXT("en rute tar fyr"), Sim.Ignite(Middle, 10.f, 0), 1);
		TestEqual(TEXT("brenner den alt, skjer ingenting"), Sim.Ignite(Middle, 10.f, 0), 0);
		Run(Sim, 1.f, Fps);
		TestTrue(TEXT("den brenner"), Sim.IsBurning(Middle) && Sim.GetFlame(Cell) > 0.9f);
		TestEqual(TEXT("uten varme sprer den seg ikke"), Sim.GetActive().Num(), 1);
		Run(Sim, 2.f, Fps);
		TestTrue(TEXT("deretter er gresset borte"), !Sim.IsBurning(Middle) && Sim.GetBurnt(Cell) == 1.f && Sim.GetFlame(Cell) == 0.f);
		TestEqual(TEXT("ingenting brenner"), Sim.GetBurningCount(), 0);
		TestEqual(TEXT("aske tar ikke fyr"), Sim.Ignite(Middle, 10.f, 3), 0);
		Run(Sim, Meadow::AshTime + Meadow::GrowTime, Fps);
		TestTrue(TEXT("gresset er tilbake"), Sim.GetActive().Num() == 0 && Sim.GetBurnt(Cell) == 0.f);
		TestEqual(TEXT("og kan brenne igjen"), Sim.Ignite(Middle, 10.f, 0), 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowSpreadTest, "Hordespill.Eng.IldenSprerSegOgStopper", MeadowTest::Flags)
bool FMeadowSpreadTest::RunTest(const FString& Parameters)
{
	using namespace MeadowTest;
	int32 Spread = 0;
	float Drift = 0.f;
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		FMeadowSim Sim = MakeMeadow(Seed);
		Sim.Ignite(Middle, 10.f, 2);
		Run(Sim, 4.f);
		TestEqual(TEXT("ilden doer ut av seg selv"), Sim.GetBurningCount(), 0);
		for (const int32 Cell : Sim.GetActive())
		{
			const FVector2f Offset = FMeadowSim::CellCenter(Cell) - Middle;
			TestTrue(TEXT("aldri lenger enn varmen rekker"), FMath::Abs(Offset.X) + FMath::Abs(Offset.Y) <= 2.f * Meadow::CellSize + 1.f);
			Drift += Offset.X * 0.8f + Offset.Y * 0.6f;
		}
		Spread += Sim.GetActive().Num();
	}
	TestTrue(TEXT("den sprer seg"), Spread > 40 * 3);
	TestTrue(TEXT("mest med vinden"), Drift > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowBareTest, "Hordespill.Eng.StienOgKantenStopperIlden", MeadowTest::Flags)
bool FMeadowBareTest::RunTest(const FString& Parameters)
{
	using namespace MeadowTest;
	FMeadowSim Sim(1);
	// En sti paa tvers.
	Sim.SetGrass([](const FVector2f& Position) { return FMath::Abs(Position.Y - 50.f) > 60.f; });
	TestEqual(TEXT("stien brenner ikke"), Sim.Ignite(Middle, 10.f, 9), 0);
	Sim.Ignite(FVector2f(50.f, 150.f), 10.f, 30);
	Run(Sim, 12.f);
	for (const int32 Cell : Sim.GetActive()) { TestTrue(TEXT("ilden kom ikke over stien"), FMeadowSim::CellCenter(Cell).Y > Middle.Y); }

	FMeadowSim Edge = MakeMeadow();
	for (const float X : { -9000.f, -3190.f, -3050.f, 3050.f, 3190.f, 9000.f })
	{
		for (const float Y : { -9000.f, -3190.f, -3050.f, 3050.f, 3190.f, 9000.f }) { Edge.Ignite(FVector2f(X, Y), 300.f, 30); }
	}
	Run(Edge, 3.f);
	TestTrue(TEXT("hjoernene brant"), Edge.GetActive().Num() > 0);
	for (const int32 Cell : Edge.GetActive())
	{
		const FVector2f Center = FMeadowSim::CellCenter(Cell);
		TestTrue(TEXT("ytterste rad er fri"), FMath::Max(FMath::Abs(Center.X), FMath::Abs(Center.Y)) < Meadow::HalfSize - Meadow::CellSize);
	}
	TestFalse(TEXT("utenfor brenner aldri"), Edge.IsBurning(FVector2f(9000.f, 0.f)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowWideTest, "Hordespill.Eng.EnStorSirkelBrennerUtover", MeadowTest::Flags)
bool FMeadowWideTest::RunTest(const FString& Parameters)
{
	using namespace MeadowTest;
	FMeadowSim Sim = MakeMeadow();
	const int32 Lit = Sim.Ignite(Middle, 420.f, 0);
	TestTrue(TEXT("det meste tar fyr, men ikke alt"), Lit > 25 && Lit < 54);
	Run(Sim, 0.3f);
	float Inside = 0.f;
	float Outside = 0.f;
	for (const int32 Cell : Sim.GetActive())
	{
		const float Distance = FMath::Sqrt(FVector2f::DistSquared(FMeadowSim::CellCenter(Cell), Middle));
		if (Distance < 150.f) { Inside = FMath::Max(Inside, Sim.GetFlame(Cell)); }
		if (Distance > 380.f) { Outside = FMath::Max(Outside, Sim.GetFlame(Cell)); }
		TestTrue(TEXT("aldri negativ foer flammene kommer"), Sim.GetBurnt(Cell) >= 0.f && Sim.GetFlame(Cell) >= 0.f);
	}
	TestTrue(TEXT("innerst brenner foerst"), Inside > Outside);

	TestEqual(TEXT("midt paa strekket"), FMeadowSim::DistanceToLane(FVector2f(50.f, 30.f), FVector2f(0.f, 0.f), FVector2f(100.f, 0.f)), 30.f);
	TestEqual(TEXT("forbi enden"), FMeadowSim::DistanceToLane(FVector2f(140.f, 0.f), FVector2f(0.f, 0.f), FVector2f(100.f, 0.f)), 40.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowLimitTest, "Hordespill.Eng.TaketHolder", MeadowTest::Flags)
bool FMeadowLimitTest::RunTest(const FString& Parameters)
{
	using namespace MeadowTest;
	FMeadowSim Sim = MakeMeadow();
	FRandomStream Random(3);
	int32 Most = 0;
	for (int32 Frame = 0; Frame < 60 * 40; ++Frame)
	{
		for (int32 Hit = 0; Hit < 5; ++Hit) { Sim.Ignite(FVector2f(Random.FRandRange(-3000.f, 3000.f), Random.FRandRange(-3000.f, 3000.f)), 300.f, 20); }
		Sim.Step(1.f / 60.f);
		Most = FMath::Max(Most, Sim.GetBurningCount());
		int32 Burning = 0;
		for (const int32 Cell : Sim.GetActive()) { Burning += Sim.GetStage(Cell) == FMeadowSim::EStage::Burning ? 1 : 0; }
		if (Burning != Sim.GetBurningCount()) { AddError(TEXT("tellingen stemmer ikke")); return false; }
	}
	TestEqual(TEXT("aldri over taket"), Most, Meadow::MaxBurning);

	Sim.Reset(1);
	TestTrue(TEXT("ny runde har helt gress"), Sim.GetActive().Num() == 0 && Sim.GetBurningCount() == 0);
	TestEqual(TEXT("som kan brenne"), Sim.Ignite(Middle, 10.f, 0), 1);

	// Spredning tar aldri plassen til nye treff.
	FMeadowSim Wild = MakeMeadow();
	Wild.Ignite(Middle, 10.f, 200);
	for (int32 Frame = 0; Frame < 60 * 20; ++Frame)
	{
		Wild.Step(1.f / 60.f);
		if (Wild.GetBurningCount() > Meadow::MaxSpreading) { AddError(TEXT("spredningen gikk over grensen")); return false; }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowEnemyTest, "Hordespill.Eng.FienderIIldenTarSkade", MeadowTest::Flags)
bool FMeadowEnemyTest::RunTest(const FString& Parameters)
{
	using namespace MeadowTest;
	FMeadowSim Sim = MakeMeadow();
	FHordeSim Horde(1);
	Horde.AddEnemy(Middle);
	Horde.AddEnemy(FVector2f(1500.f, 1500.f));
	Sim.Ignite(Middle, 10.f, 0);
	// Samme vei som AMeadowManager::BurnEnemies.
	for (int32 Index = 0; Index < Horde.Num(); ++Index)
	{
		if (Sim.IsBurning(Horde.GetPosition(Index))) { Horde.ApplyEffect(Index, EHordeEffect::Burning); }
	}
	TestTrue(TEXT("den i ilden brenner"), Horde.HasEffect(0, EHordeEffect::Burning));
	TestFalse(TEXT("den utenfor gjoer ikke"), Horde.HasEffect(1, EHordeEffect::Burning));
	const float Before = Horde.GetState(0).Health;
	Horde.Step(0.5f, FVector2f(-2900.f, -2900.f), true);
	TestTrue(TEXT("og mister liv"), Horde.GetState(0).Health < Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowFrontTest, "Hordespill.Eng.FlammeneStaarIFronten", MeadowTest::Flags)
bool FMeadowFrontTest::RunTest(const FString& Parameters)
{
	using namespace MeadowTest;
	constexpr int32 Plenty = 10000;
	constexpr float Far = 20000.f;
	TArray<FMeadowFlame> Flames;
	FMeadowSim Sim = MakeMeadow();
	Sim.GetFlames(Middle, Far, Plenty, Flames);
	TestEqual(TEXT("ingen ild, ingen flammer"), Flames.Num(), 0);

	Sim.Ignite(Middle, 10.f, 0);
	Run(Sim, 1.f);
	Sim.GetFlames(Middle, Far, Plenty, Flames);
	TestEqual(TEXT("tre paa hver side av en rute"), Flames.Num(), 12);
	for (const FMeadowFlame& Flame : Flames)
	{
		const FVector2f Offset = Flame.Place - Middle;
		TestTrue(TEXT("de heller ut mot friskt gress"), Offset.X * Flame.Out.X + Offset.Y * Flame.Out.Y > 0.f);
		TestTrue(TEXT("og staar ved ruten"), FMath::Abs(Offset.X) < 0.7f * Meadow::CellSize && FMath::Abs(Offset.Y) < 0.7f * Meadow::CellSize);
	}
	TArray<FMeadowFlame> Later;
	Run(Sim, 0.2f);
	Sim.GetFlames(Middle, Far, Plenty, Later);
	TestTrue(TEXT("de staar stille mens de brenner"), Later.Num() == Flames.Num() && Later[0].Seed == Flames[0].Seed && Later[0].Place.X == Flames[0].Place.X);
	Sim.GetFlames(Middle + FVector2f(3000.f, 0.f), 1000.f, Plenty, Flames);
	TestEqual(TEXT("ingen langt unna"), Flames.Num(), 0);
	Run(Sim, 1.f);
	Sim.GetFlames(Middle, Far, Plenty, Flames);
	TestEqual(TEXT("ingen i asken"), Flames.Num(), 0);
	TestTrue(TEXT("asken er ny"), Sim.GetAge(FMeadowSim::CellAt(Middle)) < 0.1f);
	Run(Sim, 0.5f * Meadow::AshTime);
	TestTrue(TEXT("og blir eldre"), FMath::Abs(Sim.GetAge(FMeadowSim::CellAt(Middle)) - 0.5f) < 0.1f);

	// En full flate har flammer rundt, og nesten ingen inni.
	FMeadowSim Wide = MakeMeadow();
	for (int32 X = -4; X <= 4; ++X) { for (int32 Y = -4; Y <= 4; ++Y) { Wide.Ignite(Middle + FVector2f(X * 100.f, Y * 100.f), 10.f, 0); } }
	Run(Wide, 0.5f);
	Wide.GetFlames(Middle, Far, Plenty, Flames);
	int32 Inside = 0;
	for (const FMeadowFlame& Flame : Flames) { Inside += FMath::Max(FMath::Abs(Flame.Place.X - 50.f), FMath::Abs(Flame.Place.Y - 50.f)) < 340.f ? 1 : 0; }
	TestTrue(TEXT("fronten er tett"), Flames.Num() - Inside == 108);
	TestTrue(TEXT("faa og smaa inni"), Inside > 0 && Inside < 30);
	Wide.GetFlames(Middle, Far, EffektForm::MaxFront, Flames);
	TestTrue(TEXT("aldri mer enn det er plass til"), Flames.Num() <= EffektForm::MaxFront);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeadowFlameRoomTest, "Hordespill.Eng.FlammeneFaarPlass", MeadowTest::Flags)
bool FMeadowFlameRoomTest::RunTest(const FString& Parameters)
{
	using namespace MeadowTest;
	int32 Most = 0;
	for (int32 Start = 0; Start < 4000; Start += 37)
	{
		TArray<FMeadowFlame> Flames;
		for (int32 Index = 0; Index < EffektForm::MaxFront; ++Index)
		{
			FMeadowFlame& Flame = Flames.AddDefaulted_GetRef();
			Flame.Strength = 1.f;
			Flame.Seed = Start * 13 + Index;
			Flame.bSmall = Flame.Seed % 3 != 0;
		}
		FEffektMesh Mesh(EffektForm::FrontRows);
		Mesh.Begin(FVector(-1500.0, 0.0, 1500.0));
		EffektForm::DrawFront(Mesh, Flames, Start * 0.013f);
		Mesh.End();
		Most = FMath::Max(Most, Mesh.GetUsedRows());
	}
	TestTrue(TEXT("alle flammene er med"), Most > 2000 && Most < EffektForm::FrontRows - 60);
	return true;
}

#endif
