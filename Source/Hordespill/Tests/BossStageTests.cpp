#include "../Fiender/BossSim.h"
#include "../Fiender/DangerSim.h"
#include "../Fiender/EnemyShotSim.h"
#include "../Fiender/MonsterSim.h"
#include "../Fiender/StageSim.h"
#include "../HordeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace StageTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** To hjerner i samme horde, som i ABossManager. */
	struct FPair
	{
		FHordeSim Sim{ 3 };
		FEnemyShotSim Shots;
		FBossSim First{ 3 };
		FBossSim Second{ 4 };
		FVector2f Player = FVector2f(0.f, 0.f);
		float RunTime = 0.f;

		FPair()
		{
			Second.Repeat(EHordeKind::Count, 0.f);
			Second.Reset(4);
			First.Force(EHordeKind::Bellwether, 3.f);
		}

		void Step(float Seconds)
		{
			constexpr float Dt = 1.f / 60.f;
			auto OnHit = [](float, const FVector2f&) { return true; };
			for (float Time = 0.f; Time < Seconds; Time += Dt)
			{
				RunTime += Dt;
				const bool bWasActive = First.GetView().IsActive();
				First.Step(Dt, RunTime, Player, true, Sim, Shots, OnHit);
				const FBossView& View = First.GetView();
				if (!bWasActive && View.IsActive()) { Second.Invite(EnemyKinds::OtherBoss(View.Kind), View.Round, RunTime, View.Position); }
				Second.Step(Dt, RunTime, Player, true, Sim, Shots, OnHit);
				if (Second.GetView().IsActive()) { First.Hold(RunTime); }
				Sim.Step(Dt, Player, true);
				First.Observe(Sim);
				Second.Observe(Sim);
			}
		}

		void Kill(EHordeKind Kind)
		{
			for (int32 Index = 0; Index < Sim.Num(); ++Index)
			{
				if (Sim.IsAlive(Index) && Sim.GetState(Index).Kind == Kind) { Sim.Trample(Sim.GetPosition(Index), 1.f, 1.e9f, 0.f, INDEX_NONE); }
			}
		}
	};

	/** Hvor langt en fiende av typen kommer paa to sekunder. */
	float Walk(EHordeKind Kind, float Pace)
	{
		FHordeSim Sim(5);
		FMonsterSim Brain;
		FEnemyShotSim Shots;
		Sim.SetPace(Pace);
		const FVector2f Player(0.f, 0.f);
		Sim.AddEnemy(FVector2f(2500.f, 0.f), Kind);
		for (int32 Frame = 0; Frame < 120; ++Frame)
		{
			Brain.Step(1.f / 60.f, Player, Sim, Shots, true);
			Sim.Step(1.f / 60.f, Player, true);
		}
		return 2500.f - Sim.GetPosition(0).X;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStageTimeTest, "Hordespill.Trinn.HordenLaererHvertFemteMinutt", StageTest::Flags)
bool FStageTimeTest::RunTest(const FString& Parameters)
{
	using namespace StageRules;
	FStageSim Stages;
	Stages.Reset();
	Stages.Step(299.9f, true);
	TestTrue(TEXT("Vanlig horde foerst"), Stages.GetReached() == 0 && Stages.GetSpawnScale() == 1.f && Stages.GetPace() == 1.f && Stages.GetNotice() == 0.f);
	Stages.Step(300.f, true);
	Stages.Step(301.f, true);
	TestTrue(TEXT("Fem minutter: flere"), Stages.GetSpawnScale() == MoreEnemies && !Stages.Has(EHordeStage::TwoBosses) && Stages.GetNotice() == 1.f);
	Stages.Step(304.f, true);
	TestEqual(TEXT("Beskjeden gaar bort"), Stages.GetNotice(), 0.f);
	Stages.Step(600.f, true);
	TestTrue(TEXT("Ti minutter: to bosser"), Stages.Has(EHordeStage::TwoBosses) && Stages.GetPace() == 1.f);
	Stages.Step(900.f, true);
	TestTrue(TEXT("Femten minutter: raskere, og resten varer"), Stages.GetPace() == Pace && Stages.GetSpawnScale() == MoreEnemies && Stages.Has(EHordeStage::TwoBosses));
	Stages.Step(5000.f, true);
	TestEqual(TEXT("Ingen flere trinn ennaa"), Stages.GetReached(), Num);
	Stages.Reset();
	TestEqual(TEXT("Ny runde begynner forfra"), Stages.GetReached(), 0);
	Stages.Reset(false);
	Stages.Step(5000.f, true);
	TestTrue(TEXT("Kan slaas av"), Stages.GetReached() == 0 && Stages.GetNotice() == 0.f);
	Stages.SetStart(2);
	Stages.Reset();
	Stages.Step(0.1f, true);
	TestTrue(TEXT("Kan starte senere i loepet"), Stages.Has(EHordeStage::TwoBosses) && !Stages.Has(EHordeStage::Faster));
	for (const DangerRules::FLevel& Level : DangerRules::Levels)
	{
		if (Level.Start > 0.f) { TestTrue(TEXT("Aldri samtidig med Danger Level"), FMath::Fmod(Level.Start, Period) >= 10.f && FMath::Fmod(Level.Start, Period) <= Period - 10.f); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStageNoticeTest, "Hordespill.Trinn.BeskjedenVenterPaaBossen", StageTest::Flags)
bool FStageNoticeTest::RunTest(const FString& Parameters)
{
	FStageSim Stages;
	Stages.Reset();
	Stages.Step(900.f, false);
	TestTrue(TEXT("Trinnet virker med en gang"), Stages.GetPace() > 1.f && Stages.GetNotice() == 0.f);
	Stages.Step(903.f, false);
	TestEqual(TEXT("Venter fortsatt"), Stages.GetNotice(), 0.f);
	Stages.Step(904.f, true);
	Stages.Step(905.f, false);
	TestEqual(TEXT("Vises naar det er plass"), Stages.GetNotice(), 1.f);
	Stages.Step(910.f, true);
	Stages.Step(911.f, true);
	TestEqual(TEXT("og bare en gang"), Stages.GetNotice(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStagePaceTest, "Hordespill.Trinn.FlereOgRaskereFiender", StageTest::Flags)
bool FStagePaceTest::RunTest(const FString& Parameters)
{
	for (const EHordeKind Kind : { EHordeKind::Gloamling, EHordeKind::Skitter, EHordeKind::Thornback })
	{
		const float Plain = StageTest::Walk(Kind, 1.f);
		TestTrue(TEXT("Fienden gaar"), Plain > 200.f);
		TestEqual(TEXT("Raskere"), StageTest::Walk(Kind, StageRules::Pace) / FMath::Max(1.f, Plain), StageRules::Pace, 0.04f);
	}
	// Den raskeste varianten i horden.
	TestTrue(TEXT("Spilleren er fortsatt raskest"), EnemyKinds::Get(EHordeKind::Skitter).Speed * 1.15f * StageRules::Pace < Hordespill::PlayerSpeed);

	int32 Counts[2] = {};
	for (int32 Which = 0; Which < 2; ++Which)
	{
		FHordeSim Sim(9);
		Sim.SetSpawnScale(Which == 0 ? 1.f : StageRules::MoreEnemies);
		for (int32 Frame = 0; Frame < 60 * 60; ++Frame) { Sim.UpdateSpawning(static_cast<float>(Frame) / 60.f, FVector2f(0.f, 0.f)); }
		Counts[Which] = Sim.GetAliveCount();
	}
	TestEqual(TEXT("Flere fiender"), static_cast<float>(Counts[1]) / FMath::Max(1, Counts[0]), StageRules::MoreEnemies, 0.12f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStagePairTest, "Hordespill.Trinn.ToBosserSamtidig", StageTest::Flags)
bool FStagePairTest::RunTest(const FString& Parameters)
{
	StageTest::FPair Pair;
	Pair.Step(6.f);
	TestTrue(TEXT("Begge er her"), Pair.Sim.GetAliveCount(EHordeKind::Bellwether) == 1 && Pair.Sim.GetAliveCount(EHordeKind::MotherLantern) == 1);
	TestTrue(TEXT("Hver sin hjerne"), Pair.First.GetView().Kind == EHordeKind::Bellwether && Pair.Second.GetView().Kind == EHordeKind::MotherLantern);
	Pair.Step(20.f);
	TestTrue(TEXT("Begge angriper"), Pair.First.GetView().Move != EBossMove::None && Pair.Second.GetView().Move != EBossMove::None);

	Pair.Kill(EHordeKind::Bellwether);
	Pair.Step(170.f);
	EHordeKind Next = EHordeKind::Count;
	float NextTime = 0.f;
	TestTrue(TEXT("Den andre fortsetter alene"), !Pair.First.GetView().IsActive() && Pair.Second.GetView().IsActive() && Pair.Sim.GetAliveCount(EHordeKind::MotherLantern) == 1);
	TestTrue(TEXT("Neste kamp venter paa henne"), Pair.First.GetNext(Next, NextTime) && NextTime > Pair.RunTime + BossTuning::Rest - 1.f);

	Pair.Kill(EHordeKind::MotherLantern);
	Pair.Step(10.f);
	TestTrue(TEXT("En pause foer neste"), !Pair.First.GetView().IsActive() && !Pair.Second.GetView().IsActive());
	Pair.Step(180.f);
	TestTrue(TEXT("Saa kommer begge igjen, byttet om"), Pair.First.GetView().Kind == EHordeKind::MotherLantern && Pair.Second.GetView().Kind == EHordeKind::Bellwether);
	TestTrue(TEXT("Begge er talt"), Pair.First.GetDefeated().Num() == 1 && Pair.Second.GetDefeated().Num() == 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStagePlaceTest, "Hordespill.Trinn.BosseneKommerFraHverSinSide", StageTest::Flags)
bool FStagePlaceTest::RunTest(const FString& Parameters)
{
	StageTest::FPair Pair;
	for (int32 Frame = 0; Frame < 600 && !Pair.Second.GetView().IsActive(); ++Frame) { Pair.Step(1.f / 60.f); }
	const FVector2f First = Pair.First.GetView().Position - Pair.Player;
	const FVector2f Second = Pair.Second.GetView().Position - Pair.Player;
	TestTrue(TEXT("Paa hver sin side av spilleren"), First.Size() > 500.f && Second.Size() > 500.f && First.X * Second.X + First.Y * Second.Y < 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStageOnceTest, "Hordespill.Trinn.EnBestemtBossEnGang", StageTest::Flags)
bool FStageOnceTest::RunTest(const FString& Parameters)
{
	FHordeSim Sim(1);
	FEnemyShotSim Shots;
	FBossSim Boss(1);
	float RunTime = 0.f;
	auto Step = [&](float Seconds)
	{
		for (float Time = 0.f; Time < Seconds; Time += 0.05f)
		{
			RunTime += 0.05f;
			Boss.Step(0.05f, RunTime, FVector2f(0.f, 0.f), true, Sim, Shots, [](float, const FVector2f&) { return true; });
			Sim.Step(0.05f, FVector2f(0.f, 0.f), true);
			Boss.Observe(Sim);
		}
	};
	Boss.Repeat(EHordeKind::MotherLantern, 5.f, true);
	Boss.Reset(1);
	Step(9.f);
	if (!TestTrue(TEXT("Den man ba om"), Boss.GetView().Kind == EHordeKind::MotherLantern)) { return false; }
	for (int32 Index = 0; Index < Sim.Num(); ++Index) { Sim.Trample(Sim.GetPosition(Index), 1.f, 1.e9f, 0.f, INDEX_NONE); }
	Step(400.f);
	EHordeKind Next = EHordeKind::Count;
	float NextTime = 0.f;
	TestTrue(TEXT("Ingen flere"), !Boss.GetView().IsActive() && Boss.GetDefeated().Num() == 1 && !Boss.GetNext(Next, NextTime));
	RunTime = 0.f;
	Boss.Reset(2);
	TestTrue(TEXT("Neste runde faar den samme"), Boss.GetNext(Next, NextTime) && Next == EHordeKind::MotherLantern);
	Boss.StopRepeating();
	Boss.Reset(3);
	TestTrue(TEXT("Vanlig runde igjen"), Boss.GetNext(Next, NextTime) && Next == EHordeKind::Bellwether && NextTime == BossTuning::Period);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRuleScheduleTest, "Hordespill.Trinn.ReglerFlytterBossene", StageTest::Flags)
bool FRuleScheduleTest::RunTest(const FString& Parameters)
{
	FBossSim Boss(1);
	EHordeKind Next = EHordeKind::Count;
	float NextTime = 0.f;
	Boss.SetRules(1.f, 0.7f);
	Boss.Reset(1);
	TestTrue(TEXT("Den foerste kommer tidligere"), Boss.GetNext(Next, NextTime) && FMath::Abs(NextTime - 0.7f * BossTuning::Period) < 0.01f);

	// Den andre teller fra starten av runden, ikke fra seieren.
	FHordeSim Sim(1);
	FEnemyShotSim Shots;
	float RunTime = NextTime - 1.f;
	for (int32 Frame = 0; Frame < 200 && !Boss.GetView().IsActive(); ++Frame)
	{
		RunTime += 0.05f;
		Boss.Step(0.05f, RunTime, FVector2f(0.f, 0.f), true, Sim, Shots, [](float, const FVector2f&) { return true; });
	}
	if (!TestTrue(TEXT("Den er her"), Boss.GetView().IsActive())) { return false; }
	for (int32 Index = 0; Index < Sim.Num(); ++Index) { Sim.Trample(Sim.GetPosition(Index), 1.f, 1.e9f, 0.f, INDEX_NONE); }
	Sim.Step(0.05f, FVector2f(0.f, 0.f), true);
	Boss.Observe(Sim);
	Boss.Step(0.05f, RunTime + 0.05f, FVector2f(0.f, 0.f), true, Sim, Shots, [](float, const FVector2f&) { return true; });
	TestTrue(TEXT("Og den neste ogsaa"), Boss.GetNext(Next, NextTime) && FMath::Abs(NextTime - 1.4f * BossTuning::Period) < 0.01f);

	Boss.Force(EHordeKind::MotherLantern, 5.f);
	Boss.Reset(2);
	TestTrue(TEXT("En tid man har bedt om, flyttes ikke"), Boss.GetNext(Next, NextTime) && NextTime == 5.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRulePaceTest, "Hordespill.Trinn.ReglerGjoerBossenRaskere", StageTest::Flags)
bool FRulePaceTest::RunTest(const FString& Parameters)
{
	for (const EHordeKind Kind : { EHordeKind::Bellwether, EHordeKind::MotherLantern })
	{
		float Way[2] = {};
		float AimTime[2] = {};
		for (int32 Run = 0; Run < 2; ++Run)
		{
			FHordeSim Sim(1);
			FEnemyShotSim Shots;
			FBossSim Boss(1);
			Boss.SetRules(Run == 0 ? 1.f : 1.2f, 1.f);
			Boss.Force(Kind, 3.f);
			Boss.Reset(1);
			const EBossMove Moving = Kind == EHordeKind::Bellwether ? EBossMove::Walk : EBossMove::Glide;
			const FVector2f Player(0.f, 0.f);
			float RunTime = 0.f;
			float MoveTime = 0.f;
			for (int32 Frame = 0; Frame < 2400; ++Frame)
			{
				RunTime += 1.f / 60.f;
				Boss.Step(1.f / 60.f, RunTime, Player, true, Sim, Shots, [](float, const FVector2f&) { return true; });
				const FVector2f Before = Boss.GetView().Position;
				Sim.Step(1.f / 60.f, Player, true);
				Boss.Observe(Sim);
				if (Boss.GetView().Move == Moving && Boss.GetView().Time > 0.4f && MoveTime < 0.5f) { Way[Run] += (Boss.GetView().Position - Before).Size(); MoveTime += 1.f / 60.f; }
				if (Boss.GetView().Move == EBossMove::Aim && AimTime[Run] == 0.f) { AimTime[Run] = Boss.GetView().Length; }
			}
		}
		TestTrue(TEXT("Bossen gaar fortere"), Way[0] > 0.f && Way[1] > 1.1f * Way[0] && Way[1] < 1.3f * Way[0]);
		TestEqual(TEXT("Varselet er like langt"), AimTime[1], AimTime[0]);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRuleHordeTest, "Hordespill.Trinn.ReglerGirDobbelHorde", StageTest::Flags)
bool FRuleHordeTest::RunTest(const FString& Parameters)
{
	// Sammen med trinnene i Endless, som er det meste stroemmen kan bli.
	FHordeSim Sim(1);
	Sim.SetSpawnScale(2.f * StageRules::MoreEnemies);
	TestEqual(TEXT("Taket kutter ikke"), Sim.GetSpawnScale(), 2.f * StageRules::MoreEnemies);
	int32 Alive[2] = {};
	for (int32 Run = 0; Run < 2; ++Run)
	{
		FHordeSim Horde(1);
		Horde.SetSpawnScale(Run == 0 ? 1.f : 2.f);
		for (float Time = 0.f; Time < 20.f; Time += 0.05f) { Horde.UpdateSpawning(Time, FVector2f(0.f, 0.f)); }
		Alive[Run] = Horde.GetAliveCount();
	}
	TestTrue(TEXT("Omtrent dobbelt saa mange"), Alive[1] > 1.8f * Alive[0] && Alive[1] < 2.2f * Alive[0]);
	return true;
}

#endif
