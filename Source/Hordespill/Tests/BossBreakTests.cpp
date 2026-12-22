#include "../Fiender/BossMoments.h"
#include "../Fiender/BossSim.h"
#include "../Fiender/EnemyShotSim.h"
#include "../HordeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace BreakTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr float Dt = 1.f / 60.f;

	struct FFight
	{
		FHordeSim Sim;
		FEnemyShotSim Shots;
		FBossSim Boss;
		FVector2f Player = FVector2f(0.f, 0.f);
		float RunTime = 0.f;

		explicit FFight(EHordeKind Kind)
		{
			Boss.Force(Kind, 0.f);
			for (int32 Frame = 0; Frame < 1200 && !Boss.GetView().IsActive(); ++Frame) { Step(); }
		}

		void Step()
		{
			RunTime += Dt;
			Boss.Step(Dt, RunTime, Player, true, Sim, Shots, [](float, const FVector2f&) { return false; });
			Sim.Step(Dt, Player, true);
			Boss.Observe(Sim);
		}

		int32 Find() const
		{
			for (int32 Index = 0; Index < Sim.Num(); ++Index) { if (Sim.IsAlive(Index) && EnemyKinds::IsBoss(Sim.GetState(Index).Kind)) { return Index; } }
			return INDEX_NONE;
		}

		/** Spilleren staar saa langt fra kanten av bossen og slaar bort denne andelen av livet. */
		void HitFrom(float Edge, float Share)
		{
			const int32 Index = Find();
			Player = Sim.GetPosition(Index) + FVector2f(EnemyKinds::Get(Boss.GetView().Kind).Radius + Edge, 0.f);
			Sim.HitOne(Index, FVector2f(1.f, 0.f), Sim.GetState(Index).MaxHealth * Share, 0.f, EHordeEffect::None, EHordeDamage::Basic);
			Step();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBreakLineTest, "Hordespill.Brudd.BareTettPaaFyllerLinjen", BreakTest::Flags)
bool FBreakLineTest::RunTest(const FString& Parameters)
{
	using namespace BreakRules;
	FBossBreak Line;
	TestFalse(TEXT("Langt unna"), Line.Step(0.1f, 0.5f, FarRange + 100.f));
	TestEqual(TEXT("fyller ingenting"), Line.GetShown(), 0.f);
	Line.Step(0.1f, Need * 0.5f, CloseRange);
	TestEqual(TEXT("Halvveis"), Line.GetShown(), 0.5f, 0.001f);
	Line.Step(1.f, 0.f, CloseRange + 50.f);
	TestEqual(TEXT("Litt unna: staar stille"), Line.GetShown(), 0.5f, 0.001f);
	Line.Step(1.f, 0.f, FarRange + 1.f);
	TestEqual(TEXT("Trekker seg unna: toemmes"), Line.GetShown(), 0.5f - Drain, 0.001f);
	Line.Step(100.f, 0.f, FarRange + 1.f);
	TestEqual(TEXT("Aldri under null"), Line.GetShown(), 0.f);
	Line.Step(0.1f, Need * 0.85f, 0.f);
	TestTrue(TEXT("Sier fra"), Line.IsAlmost());
	TestTrue(TEXT("Velter"), Line.Step(0.1f, Need * 0.2f, 0.f));
	TestTrue(TEXT("Ligger nede"), Line.IsBroken() && !Line.IsAlmost() && Line.GetCount() == 1);
	TestFalse(TEXT("Kan ikke velte mens den ligger"), Line.Step(BrokenTime * 0.5f, 1.f, 0.f));
	TestEqual(TEXT("Viser tiden som er igjen"), Line.GetShown(), 0.5f, 0.001f);
	Line.Step(BrokenTime, 0.f, 0.f);
	TestTrue(TEXT("Reiser seg med tom linje"), !Line.IsBroken() && Line.GetShown() == 0.f);
	TestFalse(TEXT("Neste krever mer"), Line.Step(0.1f, Need * 1.1f, 0.f));
	TestTrue(TEXT("men gaar"), Line.Step(0.1f, Need * 0.3f, 0.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBreakBossTest, "Hordespill.Brudd.BossenVelterOgReiserSeg", BreakTest::Flags)
bool FBreakBossTest::RunTest(const FString& Parameters)
{
	using namespace BreakTest;
	for (const EHordeKind Kind : { EHordeKind::Bellwether, EHordeKind::MotherLantern })
	{
		FFight Fight(Kind);
		if (!TestTrue(TEXT("Bossen er her"), Fight.Find() != INDEX_NONE)) { return false; }
		TestEqual(TEXT("Mer liv veier opp for bruddene"), Fight.Sim.GetState(Fight.Find()).MaxHealth, EnemyKinds::Get(Kind).Health * BreakRules::BossHealth, 0.1f);
		for (int32 Hit = 0; Hit < 5; ++Hit) { Fight.HitFrom(700.f, 0.05f); }
		TestTrue(TEXT("Paa avstand skjer ingenting"), Fight.Boss.GetView().Move != EBossMove::Broken && Fight.Boss.GetBreak().GetShown() == 0.f);
		for (int32 Hit = 0; Hit < 5; ++Hit) { Fight.HitFrom(100.f, 0.05f); }
		if (!TestTrue(TEXT("Tett paa velter den"), Fight.Boss.GetView().Move == EBossMove::Broken)) { continue; }

		const int32 Index = Fight.Find();
		const FVector2f Place = Fight.Sim.GetPosition(Index);
		TestEqual(TEXT("Ufarlig aa beroere"), Fight.Sim.GetTouchDamage(Index), 0.f);
		const float Before = Fight.Sim.GetState(Index).Health;
		Fight.Sim.HitOne(Index, FVector2f(1.f, 0.f), 10.f, 0.f, EHordeEffect::None, EHordeDamage::Basic);
		TestEqual(TEXT("Tar mer skade"), Before - Fight.Sim.GetState(Index).Health, 10.f * BreakRules::HurtScale, 0.01f);
		int32 Frames = 0;
		while (Fight.Boss.GetView().Move == EBossMove::Broken && Frames < 1000)
		{
			Fight.Step();
			++Frames;
		}
		TestEqual(TEXT("Saa lenge"), static_cast<float>(Frames) * Dt, BreakRules::BrokenTime, 0.1f);
		TestTrue(TEXT("Ligger omtrent stille"), (Fight.Sim.GetPosition(Fight.Find()) - Place).Size() < 200.f);
		TestEqual(TEXT("Vanlig skade igjen"), Fight.Sim.GetState(Fight.Find()).HurtScale, 1.f);
		bool bAttacks = false;
		for (int32 Frame = 0; Frame < 900; ++Frame)
		{
			Fight.Step();
			bAttacks |= Fight.Boss.GetView().GetAttackNotice() > 0.f;
		}
		TestTrue(TEXT("Angriper igjen"), bAttacks);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFinalHitTest, "Hordespill.Boss.SisteTreffKommerFoerSeieren", BreakTest::Flags)
bool FFinalHitTest::RunTest(const FString& Parameters)
{
	using namespace MomentRules;
	FBossMoments Moments;
	Moments.Arrive(EHordeKind::Bellwether, 180.f);
	Moments.Defeat(EHordeKind::Bellwether, 200.f, 4820.f);
	TestEqual(TEXT("Bremser med en gang"), Moments.GetTimeScale(), FinalScale);
	Moments.Step(0.5f);
	TestTrue(TEXT("Tett paa, og maalerne viker"), Moments.GetCloseUp() >= 1.f && Moments.GetTakeover() >= 1.f && Moments.IsTakingOver());
	TestTrue(TEXT("Seieren venter, og horden holder avstand"), Moments.GetDefeat() == 0.f && Moments.IsCalm());
	TestEqual(TEXT("Skaden"), Moments.GetFinalDamage(), 4820.f);
	Moments.Step(FinalTime);
	TestTrue(TEXT("Ferdig"), !Moments.IsFinalHit() && Moments.GetCloseUp() == 0.f && Moments.GetTimeScale() == 1.f);
	Moments.Step(1.f);
	TestEqual(TEXT("Saa seieren"), Moments.GetDefeat(), 1.f);
	TestTrue(TEXT("Fortsatt ro"), Moments.IsCalm());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLastHitTest, "Hordespill.Boss.DrapetHuskerSisteTreff", BreakTest::Flags)
bool FLastHitTest::RunTest(const FString& Parameters)
{
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(0.f, 0.f), EHordeKind::Bellwether);
	Sim.HitOne(0, FVector2f(1.f, 0.f), 100.f, 0.f, EHordeEffect::None, EHordeDamage::Basic);
	Sim.HitOne(0, FVector2f(1.f, 0.f), 5000.f, 0.f, EHordeEffect::None, EHordeDamage::Burst);
	if (!TestEqual(TEXT("Ett drap"), Sim.GetDeaths().Num(), 1)) { return false; }
	TestEqual(TEXT("Hele slaget, ikke bare livet som var igjen"), Sim.GetDeaths()[0].LastHit, 5000.f);
	return true;
}

#endif
