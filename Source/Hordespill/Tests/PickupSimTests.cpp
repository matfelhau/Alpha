#include "../PickupSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PickupTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Far(2500.f, 2500.f);

	/** Kjoerer til alt har landet, uten spiller i naerheten. */
	void Land(FPickupSim& Sim)
	{
		TArray<FPickup> Collected;
		for (int32 Frame = 0; Frame < 60; ++Frame) { Sim.Step(1.f / 60.f, Far, true, Collected); }
	}

	int32 SumValue(const TArray<FPickup>& Items)
	{
		int32 Sum = 0;
		for (const FPickup& Item : Items) { Sum += Item.Value; }
		return Sum;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupStaysTest, "Hordespill.Exp.LiggerTilSpillerenErNaer", PickupTest::Flags)
bool FPickupStaysTest::RunTest(const FString&)
{
	FPickupSim Sim;
	Sim.Drop(EPickupType::Exp, FVector2f(0.f, 0.f), 1);
	PickupTest::Land(Sim);
	const FVector2f Before = Sim.GetItems()[0].Position;
	PickupTest::Land(Sim);
	TestEqual(TEXT("Biten ligger der"), Sim.Num(), 1);
	TestTrue(TEXT("Den ligger i ro"), (Sim.GetItems()[0].Position - Before).Size() < 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupCollectTest, "Hordespill.Exp.TrekkesInnVedAlleBildefrekvenser", PickupTest::Flags)
bool FPickupCollectTest::RunTest(const FString&)
{
	for (const float Fps : { 15.f, 30.f, 60.f, 240.f })
	{
		FPickupSim Sim;
		Sim.Drop(EPickupType::Exp, FVector2f(0.f, 0.f), 3);
		PickupTest::Land(Sim);
		TArray<FPickup> Collected;
		// Spilleren loeper forbi i full fart, 150 cm unna.
		FVector2f Player = Sim.GetItems()[0].Position + FVector2f(-600.f, 150.f);
		for (int32 Frame = 0; Frame < Fps * 3.f; ++Frame)
		{
			Player.X += 620.f / Fps;
			Sim.Step(1.f / Fps, Player, true, Collected);
		}
		TestEqual(FString::Printf(TEXT("Plukket opp en gang ved %.0f FPS"), Fps), Collected.Num(), 1);
		TestEqual(TEXT("Verdien er bevart"), PickupTest::SumValue(Collected), 3);
		TestEqual(TEXT("Borte fra bakken"), Sim.Num(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupDeadTest, "Hordespill.Exp.IkkeEtterDoeden", PickupTest::Flags)
bool FPickupDeadTest::RunTest(const FString&)
{
	FPickupSim Sim;
	Sim.Drop(EPickupType::Exp, FVector2f(0.f, 0.f), 1);
	PickupTest::Land(Sim);
	TArray<FPickup> Collected;
	for (int32 Frame = 0; Frame < 60; ++Frame) { Sim.Step(1.f / 60.f, Sim.GetItems()[0].Position, false, Collected); }
	TestEqual(TEXT("Ingenting plukkes opp"), Collected.Num(), 0);
	Sim.Reset();
	TestEqual(TEXT("Ny runde rydder bakken"), Sim.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupFullTest, "Hordespill.Exp.IngentingTapesNaarDetErFullt", PickupTest::Flags)
bool FPickupFullTest::RunTest(const FString&)
{
	FPickupSim Sim;
	const int32 Dropped = FPickupSim::MaxItems + 700;
	for (int32 Index = 0; Index < Dropped; ++Index) { Sim.Drop(EPickupType::Exp, FVector2f(Index % 50 * 20.f, Index / 50 * 20.f), 1); }
	TestEqual(TEXT("Antallet er begrenset"), Sim.Num(), FPickupSim::MaxItems);
	TestEqual(TEXT("Summen er lik"), PickupTest::SumValue(Sim.GetItems()), Dropped);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FExpLevelTest, "Hordespill.Exp.Nivaa", PickupTest::Flags)
bool FExpLevelTest::RunTest(const FString&)
{
	FExpProgress Progress;
	TestEqual(TEXT("Starter paa 1"), Progress.GetLevel(), 1);
	TestEqual(TEXT("Under grensen"), Progress.Add(FExpProgress::ToNext(1) - 1), 0);
	TestEqual(TEXT("Naar grensen"), Progress.Add(1), 1);
	TestEqual(TEXT("Nivaa 2 fra null"), Progress.GetExp(), 0);
	TestEqual(TEXT("Flere nivaaer paa en gang"), Progress.Add(FExpProgress::ToNext(2) + FExpProgress::ToNext(3) + 2), 2);
	TestEqual(TEXT("Resten tas med"), Progress.GetExp(), 2);
	for (int32 Level = 1; Level < 100; ++Level) { TestTrue(TEXT("Hvert nivaa krever mer"), FExpProgress::ToNext(Level + 1) > FExpProgress::ToNext(Level)); }
	Progress.Reset();
	TestEqual(TEXT("Ny runde"), Progress.GetLevel(), 1);
	return true;
}

#endif
