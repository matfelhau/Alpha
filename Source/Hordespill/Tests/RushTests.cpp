#include "../Fiender/BossSim.h"
#include "../Fiender/EnemyShotSim.h"
#include "../HordeSim.h"
#include "../Records/RushRecord.h"
#include "../Story/RushSim.h"
#include "Misc/AutomationTest.h"

#include <limits>

#if WITH_DEV_AUTOMATION_TESTS

namespace RushTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRushLineTest, "Hordespill.BossRush.EnEtterEn", RushTest::Flags)
bool FRushLineTest::RunTest(const FString&)
{
	const TArray<EHordeKind> Bosses = RushRules::GetBosses();
	TestTrue(TEXT("Begge bossene er med"), Bosses.Contains(EHordeKind::Bellwether) && Bosses.Contains(EHordeKind::MotherLantern));
	for (const int32 Fps : { 30, 60, 144 })
	{
		FHordeSim Sim(1);
		FEnemyShotSim Shots;
		FBossSim Boss(1);
		// Fra runden foer. Koeen skal gjelde i stedet.
		Boss.Repeat(EHordeKind::Bellwether, 1.f, true);
		Boss.Line(Bosses, RushRules::First, RushRules::Pause);
		Boss.Reset(1);
		TArray<EHordeKind> Came;
		TArray<float> At;
		float Lived = 0.f;
		float Fell = 0.f;
		bool bWasAlive = false;
		bool bAlone = true;
		const float Dt = 1.f / Fps;
		for (float Time = Dt; Time < 90.f; Time += Dt)
		{
			Boss.Step(Dt, Time, FVector2f(0.f, 0.f), true, Sim, Shots, [](float, const FVector2f&) { return false; });
			const bool bAlive = Boss.GetView().IsActive();
			if (bAlive && !bWasAlive)
			{
				Came.Add(Boss.GetView().Kind);
				At.Add(Time - Fell);
				Lived = 0.f;
				TestEqual(TEXT("Vanlig styrke, ogsaa sent i koeen"), Boss.GetView().Round, 0);
			}
			if (!bAlive && bWasAlive) { Fell = Time; }
			bWasAlive = bAlive;
			Lived += Dt;
			int32 Living = 0;
			for (const EHordeKind Kind : Bosses) { Living += Sim.GetAliveCount(Kind); }
			bAlone &= Living <= 1;
			if (bAlive && Lived > 5.f)
			{
				Sim.HitBurst(Boss.GetView().Position, 100.f, 100000.f, 0.f, 0.f, EHordeEffect::None, EHordeDamage::Burst);
			}
			Sim.Step(Dt, FVector2f(0.f, 0.f), true);
		}
		TestTrue(TEXT("Alle kommer i den faste rekkefoelgen, en gang hver"), Came == Bosses);
		TestTrue(TEXT("Aldri to samtidig"), bAlone);
		for (int32 Index = 0; Index < At.Num(); ++Index)
		{
			TestEqual(TEXT("Rett etter hverandre"), At[Index], Index == 0 ? RushRules::First : RushRules::Pause, 0.2f);
		}
		EHordeKind Next = EHordeKind::Count;
		float When = 0.f;
		TestFalse(TEXT("og etter den siste kommer ingen"), Boss.GetNext(Next, When));

		// Neste vanlige runde har de vanlige bossene igjen.
		Boss.StopRepeating();
		Boss.Reset(2);
		TestTrue(TEXT("Den vanlige runden er som foer"), Boss.GetNext(Next, When) && When == BossTuning::Period);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRushTimeTest, "Hordespill.BossRush.TidPerBoss", RushTest::Flags)
bool FRushTimeTest::RunTest(const FString&)
{
	FRushSim Rush;
	TestFalse(TEXT("Uten bosser er det ingen Boss Rush"), Rush.IsActive());
	Rush.Start({});
	TestFalse(TEXT("heller ikke naar den startes"), Rush.IsActive() || Rush.Step(1.f, {}));

	Rush.Start(RushRules::GetBosses());
	TArray<FRundeBosskamp> Fights;
	TestTrue(TEXT("Alle staar i listen fra start"), !Rush.Step(1.f, Fights) && Rush.GetNeeded() == RushRules::GetBosses().Num() && Rush.GetDone() == 0 && Rush.GetTotal() == 0.f);
	Fights.Add({ TEXT("A"), 4.f, 46.f, true });
	Rush.Step(1.f, Fights);
	TestTrue(TEXT("Den foerste er slaatt"), Rush.GetDone() == 1 && Rush.GetTimes()[0].Seconds == 42.f && !Rush.IsCleared());
	Fights.Add({ TEXT("B"), 55.f, 100.f, false });
	Rush.Step(1.f, Fights);
	TestTrue(TEXT("Den andre er i gang"), Rush.GetDone() == 1 && Rush.GetTimes()[1].Seconds == 45.f);
	Fights[1].To = 133.f;
	Fights[1].bDefeated = true;
	TestTrue(TEXT("Alle er slaatt, og seieren vises foerst"), !Rush.Step(0.1f, Fights) && Rush.IsCleared());
	TestEqual(TEXT("Pausen er ikke med i tiden"), Rush.GetTotal(), 120.f);
	int32 Ends = 0;
	for (int32 Frame = 0; Frame < 600; ++Frame) { Ends += Rush.Step(1.f / 60.f, Fights) ? 1 : 0; }
	TestEqual(TEXT("Runden avsluttes en gang"), Ends, 1);
	Rush.Fail();
	TestTrue(TEXT("Et fall etterpaa endrer ingenting"), Rush.IsCleared());

	Rush.Start(RushRules::GetBosses());
	Fights.SetNum(1);
	Rush.Step(1.f, Fights);
	Rush.Fail();
	TestTrue(TEXT("Et fall underveis er tapt, og tiden mot den foerste staar"), Rush.GetState() == ERushState::Failed && Rush.GetTimes()[0].bDefeated && !Rush.GetTimes()[1].bDefeated && !Rush.Step(10.f, Fights));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRushRecordTest, "Hordespill.BossRush.Rekorden", RushTest::Flags)
bool FRushRecordTest::RunTest(const FString&)
{
	const FName Ram(TEXT("Bellwether"));
	const FName Moth(TEXT("MotherLantern"));
	FRushRecord Record;
	TestFalse(TEXT("En runde som ikke ble klart, er ingen rekord"), Record.Add({ { Ram, 50.f } }, false, TEXT("aurora")));
	TestTrue(TEXT("men tiden mot bossen teller"), Record.GetTime(Ram) == 50.f && Record.GetTime(Moth) == 0.f && Record.Best == 0.f);
	TestTrue(TEXT("Den foerste som er klart, er rekord"), Record.Add({ { Ram, 60.f }, { Moth, 80.f } }, true, TEXT("juniper")));
	TestTrue(TEXT("Summen, og beste tid for hver"), Record.Best == 140.f && Record.Bosses == 2 && Record.Character == TEXT("juniper") && Record.GetTime(Ram) == 50.f && Record.GetTime(Moth) == 80.f);
	TestFalse(TEXT("Lik tid er ikke bedre"), Record.Add({ { Ram, 60.f }, { Moth, 80.f } }, true, TEXT("aurora")));
	TestFalse(TEXT("Faerre bosser slaar ikke flere"), Record.Add({ { Ram, 40.f } }, true, TEXT("aurora")));
	TestTrue(TEXT("Rekorden staar"), Record.Best == 140.f && Record.Character == TEXT("juniper"));

	// Spilleren har vaert innom en eldre utgave, og begge har noe.
	FRushRecord Other;
	Other.Add({ { Ram, 45.f }, { Moth, 85.f } }, true, TEXT("lyric"));
	Other.Merge(Record);
	TestTrue(TEXT("Det beste av begge"), Other.Best == 130.f && Other.Character == TEXT("lyric") && Other.GetTime(Ram) == 40.f && Other.GetTime(Moth) == 80.f);

	Other.Times.Add(Ram, -3.f);
	Other.Best = std::numeric_limits<float>::infinity();
	Other.Limit();
	TestTrue(TEXT("Oedelagte tall fjernes, og resten staar"), Other.Best == 0.f && Other.Bosses == 0 && Other.GetTime(Ram) == 0.f && Other.GetTime(Moth) == 80.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRushCardTest, "Hordespill.BossRush.EttKortvalgPerBoss", RushTest::Flags)
bool FRushCardTest::RunTest(const FString&)
{
	const TArray<EHordeKind> Bosses = RushRules::GetBosses();
	TestTrue(TEXT("Valget kommer foer den neste bossen varsles"), RushRules::CardDelay < RushRules::Pause - BossTuning::AnnounceTime);
	for (const int32 Fps : { 30, 144 })
	{
		FRushSim Rush;
		Rush.Start(Bosses);
		TArray<FRundeBosskamp> Fights;
		TArray<EHordeKind> Fallen;
		EHordeKind Boss = EHordeKind::Count;
		const float Dt = 1.f / Fps;
		for (int32 Index = 0; Index < Bosses.Num(); ++Index)
		{
			Fights.Add({ TEXT("Boss"), 0.f, 30.f, false });
			for (float Time = 0.f; Time < 10.f; Time += Dt) { Rush.Step(Dt, Fights); TestFalse(TEXT("Ingen kort mens bossen lever"), Rush.TakeCard(Boss)); }
			Fights.Last().bDefeated = true;
			for (float Time = 0.f; Time < RushRules::Pause; Time += Dt)
			{
				Rush.Step(Dt, Fights);
				if (!Rush.TakeCard(Boss)) { continue; }
				Fallen.Add(Boss);
				TestEqual(TEXT("Seieren vises foerst"), Time, RushRules::CardDelay, 0.1f);
			}
		}
		TArray<EHordeKind> Wanted = Bosses;
		Wanted.Pop();
		TestTrue(TEXT("Ett for hver boss, unntatt den siste"), Fallen == Wanted);
	}
	return true;
}

#endif
