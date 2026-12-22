#include "../ChestSim.h"
#include "../Fiender/BossMoments.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace MomentTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMomentArriveTest, "Hordespill.Boss.AnkomstenGaarSakteIToSekunder", MomentTest::Flags)
bool FMomentArriveTest::RunTest(const FString& Parameters)
{
	FBossMoments Moments;
	TestEqual(TEXT("Vanlig fart uten boss"), Moments.GetTimeScale(), 1.f);
	Moments.Arrive(EHordeKind::Bellwether, 180.f);
	Moments.Step(0.5f);
	TestEqual(TEXT("Sakte"), Moments.GetTimeScale(), MomentRules::ArriveScale);
	TestEqual(TEXT("Helt synlig"), Moments.GetArrival(), 1.f);
	TestFalse(TEXT("Horden kommer fortsatt"), Moments.IsCalm());
	Moments.Step(1.4f);
	TestTrue(TEXT("Paa vei opp igjen"), Moments.GetTimeScale() > MomentRules::ArriveScale && Moments.GetTimeScale() < 1.f);
	Moments.Step(0.2f);
	TestEqual(TEXT("Vanlig fart etter to sekunder"), Moments.GetTimeScale(), 1.f);
	TestFalse(TEXT("Ferdig"), Moments.IsArriving());
	Moments.Arrive(EHordeKind::MotherLantern, 360.f);
	Moments.Reset();
	TestEqual(TEXT("Ny runde gir vanlig fart"), Moments.GetTimeScale(), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMomentDefeatTest, "Hordespill.Boss.SeierenViserTidenOgGirRo", MomentTest::Flags)
bool FMomentDefeatTest::RunTest(const FString& Parameters)
{
	FBossMoments Moments;
	Moments.Arrive(EHordeKind::Bellwether, 180.f);
	Moments.Step(0.5f);
	Moments.Defeat(EHordeKind::Bellwether, 221.f);
	TestEqual(TEXT("Tiden kampen tok"), Moments.GetFightTime(), 41.f);
	TestEqual(TEXT("Faller den med en gang, er farten vanlig"), Moments.GetTimeScale(), 1.f);
	TestTrue(TEXT("Horden holder avstand"), Moments.IsCalm());
	Moments.Step(1.f);
	TestEqual(TEXT("Synlig"), Moments.GetDefeat(), 1.f);
	Moments.Step(MomentRules::DefeatTime);
	TestFalse(TEXT("Saa kommer den igjen"), Moments.IsCalm());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNewEnemyTest, "Hordespill.Fiender.NyFiendeVisesEnGang", MomentTest::Flags)
bool FNewEnemyTest::RunTest(const FString& Parameters)
{
	FNewEnemyCards Cards;
	Cards.See(EHordeKind::Gloamling);
	Cards.See(EHordeKind::Bellwether);
	Cards.Step(0.5f, true);
	TestEqual(TEXT("Ikke den vanlige, og ikke bosser"), Cards.GetShown(), 0.f);
	Cards.See(EHordeKind::Skitter);
	Cards.See(EHordeKind::Thornback);
	Cards.Step(1.f, false);
	TestEqual(TEXT("Venter mens noe annet vises"), Cards.GetShown(), 0.f);
	Cards.Step(1.f, true);
	TestTrue(TEXT("Den foerste"), Cards.GetKind() == EHordeKind::Skitter && Cards.GetShown() >= 1.f);
	Cards.Step(MomentRules::EnemyCardTime, true);
	TestTrue(TEXT("Saa den neste"), Cards.GetKind() == EHordeKind::Thornback);
	Cards.Clear();
	for (int32 Index = 0; Index < 10; ++Index) { Cards.See(EHordeKind::Skitter); }
	Cards.Step(1.f, true);
	TestEqual(TEXT("Aldri to ganger"), Cards.GetShown(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChestOddsTest, "Hordespill.Kister.SenereBosserGirBedreSjanser", MomentTest::Flags)
bool FChestOddsTest::RunTest(const FString& Parameters)
{
	FChestSim Sim(3);
	Sim.Drop(FVector2f(0.f, 0.f), EHordeKind::Bellwether);
	Sim.Drop(FVector2f(900.f, 0.f), EHordeKind::MotherLantern);
	TestEqual(TEXT("Foerste boss"), Sim.GetChests()[0].Round, 0);
	TestEqual(TEXT("Andre boss"), Sim.GetChests()[1].Round, 1);
	int32 Before = 0;
	for (int32 Round = 0; Round < 20; ++Round)
	{
		const int32 Three = ChestRules::GetPercent(Round, 3), Four = ChestRules::GetPercent(Round, 4), Five = ChestRules::GetPercent(Round, 5);
		TestEqual(TEXT("Hundre til sammen"), Three + Four + Five, 100);
		TestTrue(TEXT("Aldri daarligere, og alle kan komme"), Four + 2 * Five >= Before && Three > 0);
		Before = Four + 2 * Five;
	}
	Sim.Reset(4);
	Sim.Drop(FVector2f(0.f, 0.f), EHordeKind::Bellwether);
	TestEqual(TEXT("Ny runde begynner forfra"), Sim.GetChests()[0].Round, 0);
	return true;
}

#endif
