#include "../Fiender/BossSim.h"
#include "../Fiender/EnemyShotSim.h"
#include "../Fiender/TrainingSim.h"
#include "../HordeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TrainingTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using ERow = FTrainingSetup::ERow;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainingSetupTest, "Hordespill.Training.ValgeneHolderSegInnenfor", TrainingTest::Flags)
bool FTrainingSetupTest::RunTest(const FString&)
{
	using namespace TrainingTest;
	FTrainingSetup Setup;
	Setup.Change(ERow::Enemy, -1);
	TestTrue(TEXT("Rundt til den siste"), Setup.Enemy == EHordeKind::Lampwisp);
	for (int32 Step = 0; Step < 5; ++Step)
	{
		Setup.Change(ERow::Enemy, 1);
		TestFalse(TEXT("Aldri en boss her"), EnemyKinds::IsBoss(Setup.Enemy));
	}
	TestTrue(TEXT("En runde gjennom alle"), Setup.Enemy == EHordeKind::Lampwisp);

	Setup.Enemy = EHordeKind::Thornback;
	Setup.Count = 40;
	const int32 Most = EnemyKinds::Get(EHordeKind::Thornback).MaxAlive;
	TestEqual(TEXT("Taket til typen"), Setup.GetCount(), Most);
	Setup.Change(ERow::Count, 1);
	TestEqual(TEXT("Paa taket skjer ikke noe"), Setup.Count, 40);
	Setup.Change(ERow::Count, -1);
	TestEqual(TEXT("Ned synes med en gang"), Setup.GetCount(), 20);
	for (int32 Step = 0; Step < 20; ++Step) { Setup.Change(ERow::Count, -1); }
	TestEqual(TEXT("Ingen fiender"), Setup.GetCount(), 0);

	for (int32 Step = 0; Step < 20; ++Step) { Setup.Change(ERow::Level, -1); }
	TestEqual(TEXT("Laveste nivaa"), Setup.Level, 1);
	Setup.Change(ERow::Boss, 1);
	TestTrue(TEXT("Foerste boss"), Setup.Boss == EHordeKind::Bellwether);
	Setup.Change(ERow::Boss, 1);
	Setup.Change(ERow::Boss, 1);
	TestTrue(TEXT("Av igjen"), Setup.Boss == EHordeKind::Count);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainingFlokkTest, "Hordespill.Training.FlokkenFyllesOpp", TrainingTest::Flags)
bool FTrainingFlokkTest::RunTest(const FString&)
{
	const FVector2f Corner(Hordespill::ArenaHalfSize - 100.f, Hordespill::ArenaHalfSize - 100.f);
	for (const FVector2f& Player : { FVector2f(0.f, 0.f), Corner })
	{
		FTrainingSetup Setup;
		Setup.Enemy = EHordeKind::Thornback;
		Setup.Count = 10;
		FHordeSim Sim(3);
		FTrainingSim Training;
		Training.Reset(Setup, 4);
		Training.Step(0.f, Player, Sim);
		TestEqual(TEXT("Alle er der med en gang"), Sim.GetAliveCount(EHordeKind::Thornback), 10);
		TestEqual(TEXT("Ingen andre typer"), Sim.GetAliveCount(), 10);
		for (int32 Index = 0; Index < Sim.Num(); ++Index)
		{
			TestTrue(TEXT("Ingen rett oppaa spilleren"), FVector2f::Distance(Sim.GetPosition(Index), Player) > FTrainingSim::NearDistance * 0.7f);
		}
		TBitArray<> Struck(false, EnemyKinds::TotalSlots);
		Sim.HitInCircle(Player, 4000.f, 10000.f, 0.f, EHordeEffect::None, Struck, [](const FHordeSimHit&) {});
		TestEqual(TEXT("Alle falt"), Sim.GetAliveCount(), 0);
		Training.Step(0.1f, Player, Sim);
		TestTrue(TEXT("De kommer ikke tilbake samtidig"), Sim.GetAliveCount() < 5);
		for (float Time = 0.f; Time < FTrainingSim::RefillTime + 1.f; Time += 0.1f)
		{
			Sim.Step(0.1f, Player, false);
			Sim.ClearDeaths();
			Training.Step(0.1f, Player, Sim);
		}
		TestEqual(TEXT("Hele flokken er tilbake"), Sim.GetAliveCount(), 10);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainingSkadeTest, "Hordespill.Training.SkadePerSekund", TrainingTest::Flags)
bool FTrainingSkadeTest::RunTest(const FString&)
{
	for (const float Frame : { 1.f / 144.f, 1.f / 30.f, 0.1f })
	{
		FDamageRate Rate;
		for (float Time = 0.f; Time < 3.f; Time += Frame) { Rate.Step(Frame, 0.0); }
		TestEqual(TEXT("Ingenting uten treff"), Rate.Get(), 0.f);
		double Total = 0.0;
		for (float Time = 0.f; Time < 2.f; Time += Frame) { Total += 100.0 * Frame; Rate.Step(Frame, Total); }
		TestEqual(TEXT("Riktig foer vinduet er fullt"), Rate.Get(), 100.f, 6.f);
		for (float Time = 0.f; Time < 20.f; Time += Frame) { Total += 100.0 * Frame; Rate.Step(Frame, Total); }
		TestEqual(TEXT("Jevn skade gir jevnt tall"), Rate.Get(), 100.f, 6.f);
		for (float Time = 0.f; Time < FDamageRate::Window + 0.5f; Time += Frame) { Rate.Step(Frame, Total); }
		TestEqual(TEXT("Tilbake til null naar man slutter"), Rate.Get(), 0.f);
	}
	FDamageRate Stall;
	Stall.Step(0.1f, 50.0);
	Stall.Step(60.f, 50.0);
	TestEqual(TEXT("Et langt hakk toemmer vinduet"), Stall.Get(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrainingBossTest, "Hordespill.Training.BossenKommerTilbake", TrainingTest::Flags)
bool FTrainingBossTest::RunTest(const FString&)
{
	auto Run = [](FBossSim& Boss, FHordeSim& Sim, float& RunTime, float Seconds)
	{
		FEnemyShotSim Shots;
		for (float Time = 0.f; Time < Seconds; Time += 0.05f)
		{
			RunTime += 0.05f;
			Boss.Step(0.05f, RunTime, FVector2f(0.f, 0.f), true, Sim, Shots, [](float, const FVector2f&) { return false; });
			Sim.Step(0.05f, FVector2f(0.f, 0.f), true);
			Boss.Observe(Sim);
		}
	};
	{
		FHordeSim Sim(1);
		FBossSim Boss(1);
		Boss.Repeat(EHordeKind::MotherLantern, 2.f);
		Boss.Reset(1);
		float RunTime = 0.f;
		for (int32 Visit = 0; Visit < 3; ++Visit)
		{
			Run(Boss, Sim, RunTime, 12.f);
			TestEqual(TEXT("Den samme bossen er ute"), Sim.GetAliveCount(EHordeKind::MotherLantern), 1);
			TBitArray<> Struck(false, EnemyKinds::TotalSlots);
			Sim.HitInCircle(FVector2f(0.f, 0.f), 10000.f, 1.e6f, 0.f, EHordeEffect::None, Struck, [](const FHordeSimHit&) {});
		}
		TestEqual(TEXT("Aldri den andre"), Sim.GetAliveCount(EHordeKind::Bellwether), 0);
	}
	{
		FHordeSim Sim(1);
		FBossSim Boss(1);
		Boss.Repeat(EHordeKind::Count, 0.f);
		Boss.Reset(1);
		float RunTime = 170.f;
		Run(Boss, Sim, RunTime, 30.f);
		EHordeKind Kind = EHordeKind::Count;
		float Next = 0.f;
		TestEqual(TEXT("Ingen boss naar den er av"), Sim.GetAliveCount(), 0);
		TestFalse(TEXT("Og ingen er ventet"), Boss.GetNext(Kind, Next));
		Boss.StopRepeating();
		Boss.Reset(1);
		TestTrue(TEXT("Vanlig plan igjen"), Boss.GetNext(Kind, Next) && Kind == EHordeKind::Bellwether && Next == BossTuning::Period);
	}
	return true;
}

#endif
