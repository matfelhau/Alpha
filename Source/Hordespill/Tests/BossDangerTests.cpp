#include "../Fiender/BossSim.h"
#include "../Fiender/DangerSim.h"
#include "../HordeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace DangerTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	void Run(FDangerSim& Danger, float From, float To)
	{
		for (float Time = From; Time < To; Time += 0.1f) { Danger.Step(Time); }
		Danger.Step(To);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDangerClimbTest, "Hordespill.Fare.NivaaetStigerOgSierFra", DangerTest::Flags)
bool FDangerClimbTest::RunTest(const FString& Parameters)
{
	using namespace DangerRules;
	FDangerSim Danger;
	Danger.Reset();
	for (int32 Index = 1; Index < NumLevels; ++Index)
	{
		TestTrue(TEXT("Alltid farligere og bedre betalt"), Levels[Index].Start > Levels[Index - 1].Start && Levels[Index].Strength.Health > Levels[Index - 1].Strength.Health && Levels[Index].Strength.Damage > Levels[Index - 1].Strength.Damage && Levels[Index].Reward > Levels[Index - 1].Reward);
		TestTrue(TEXT("Ikke samtidig med en boss"), FMath::Fmod(Levels[Index].Start, BossTuning::Period) >= 20.f && FMath::Fmod(Levels[Index].Start, BossTuning::Period) <= BossTuning::Period - 20.f);
		DangerTest::Run(Danger, Levels[Index - 1].Start, Levels[Index].Start - 0.5f);
		TestEqual(TEXT("Ikke ennaa"), Danger.GetLevel(), Index);
		TestEqual(TEXT("Ingen beskjed"), Danger.GetNotice(), 0.f);
		DangerTest::Run(Danger, Levels[Index].Start - 0.4f, Levels[Index].Start + 1.f);
		TestEqual(TEXT("Neste nivaa"), Danger.GetLevel(), Index + 1);
		TestEqual(TEXT("Beskjeden vises"), Danger.GetNotice(), 1.f);
	}
	Danger.Step(5000.f);
	TestEqual(TEXT("Stopper paa det hoeyeste"), Danger.GetLevel(), NumLevels);
	Danger.Reset();
	TestTrue(TEXT("Ny runde begynner forfra"), Danger.GetLevel() == 1 && Danger.GetReward() == 1.f && Danger.GetNotice() == 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDangerRewardTest, "Hordespill.Fare.HvertNivaaLoennerSinEgenTid", DangerTest::Flags)
bool FDangerRewardTest::RunTest(const FString& Parameters)
{
	FDangerSim Danger;
	Danger.Reset();
	TestEqual(TEXT("Uten tid"), Danger.GetAverageReward(), 1.f);
	DangerTest::Run(Danger, 0.f, 119.f);
	TestEqual(TEXT("Foerste nivaa gir det vanlige"), Danger.GetAverageReward(), 1.f, 0.0001f);
	DangerTest::Run(Danger, 119.f, 240.f);
	// To minutter til 1, og to til 1,2.
	TestEqual(TEXT("Snittet"), Danger.GetAverageReward(), 1.1f, 0.001f);
	DangerTest::Run(Danger, 240.f, 720.f);
	TestEqual(TEXT("Anslaget er likt det runden gir"), DangerRules::GetPaidSeconds(720.f), 720.f * Danger.GetAverageReward(), 0.5f);
	TestEqual(TEXT("Ti minutter"), DangerRules::GetPaidSeconds(600.f), 804.f, 0.01f);
	TestEqual(TEXT("Ingen tid"), DangerRules::GetPaidSeconds(0.f), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDangerStepTest, "Hordespill.Fare.BildeneEndrerIkkeBetalingen", DangerTest::Flags)
bool FDangerStepTest::RunTest(const FString& Parameters)
{
	for (int32 Level = 1; Level <= DangerRules::NumLevels; ++Level)
	{
		for (const bool bClimbs : { true, false })
		{
			for (const float End : { 120.f, 140.f, 300.f, 720.f })
			{
				FDangerSim Whole, Late, Small;
				for (FDangerSim* Danger : { &Whole, &Late, &Small }) { Danger->SetStart(Level, bClimbs); Danger->Reset(); }
				Whole.Step(End);
				for (int32 Index = 1; Index < DangerRules::NumLevels; ++Index) { Late.Step(FMath::Min(DangerRules::Levels[Index].Start + 0.125f, End)); }
				Late.Step(End);
				DangerTest::Run(Small, 0.f, End);
				TestEqual(TEXT("Samme nivaa"), Late.GetLevel(), Whole.GetLevel());
				TestEqual(TEXT("Rett over grensene"), Late.GetAverageReward(), Whole.GetAverageReward(), 0.00001f);
				TestEqual(TEXT("Vanlige bilder"), Small.GetAverageReward(), Whole.GetAverageReward(), 0.00001f);
				if (!bClimbs) { TestEqual(TEXT("Laast nivaa har fast sats"), Whole.GetAverageReward(), DangerRules::Levels[Level - 1].Reward, 0.00001f); }
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDangerStartTest, "Hordespill.Fare.KanStarteHoeyereOgStaaStille", DangerTest::Flags)
bool FDangerStartTest::RunTest(const FString& Parameters)
{
	FDangerSim Danger;
	Danger.SetStart(3);
	TestEqual(TEXT("Gjelder foerst fra neste runde"), Danger.GetLevel(), 1);
	Danger.Reset();
	Danger.Step(1.f);
	TestTrue(TEXT("Starter paa tre og sier fra"), Danger.GetLevel() == 3 && Danger.GetNotice() > 0.f);
	Danger.Step(121.f);
	TestEqual(TEXT("Stiger derfra"), Danger.GetLevel(), 4);
	Danger.SetStart(2, false);
	Danger.Reset();
	Danger.Step(900.f);
	TestEqual(TEXT("Holdes fast"), Danger.GetLevel(), 2);
	Danger.SetStart(99);
	Danger.Reset();
	TestEqual(TEXT("Aldri over det hoeyeste"), Danger.GetLevel(), DangerRules::NumLevels);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDangerStrengthTest, "Hordespill.Fare.HordenBlirSterkereMenIkkeBossene", DangerTest::Flags)
bool FDangerStrengthTest::RunTest(const FString& Parameters)
{
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	Sim.SetStrength({ 1.5f, 1.3f });
	Sim.AddEnemy(FVector2f(500.f, 0.f));
	Sim.AddEnemy(FVector2f(1500.f, 0.f), EHordeKind::Bellwether);
	const FHordeKindStats& Common = EnemyKinds::Get(EHordeKind::Gloamling);
	TestEqual(TEXT("Den som alt var her"), Sim.GetState(0).Health, Common.Health);
	TestEqual(TEXT("Den nye"), Sim.GetState(1).Health, Common.Health * 1.5f, 0.001f);
	TestEqual(TEXT("Hele livet"), Sim.GetState(1).MaxHealth, Sim.GetState(1).Health);
	TestEqual(TEXT("Skaden"), Sim.GetTouchDamage(1), Common.TouchDamage * 1.3f, 0.001f);
	TestEqual(TEXT("Bossen har vanlig liv"), Sim.GetState(2).Health, EnemyKinds::Get(EHordeKind::Bellwether).Health);
	TestEqual(TEXT("og vanlig skade"), Sim.GetTouchDamage(2), EnemyKinds::Get(EHordeKind::Bellwether).TouchDamage);
	Sim.Reset(2);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	TestEqual(TEXT("Ny runde er vanlig"), Sim.GetState(0).Health, Common.Health);
	return true;
}

#endif
