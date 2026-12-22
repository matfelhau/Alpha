#include "../Records/RecordBook.h"
#include "../Story/RushResult.h"
#include "../StoryUi/RushDrawing.h"
#include "../StoryUi/StoryDrawing.h"
#include "../StoryUi/StoryText.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace RushPageTest { constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter; }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRushPageTest, "Hordespill.BossRushSider.Siden", RushPageTest::Flags)
bool FRushPageTest::RunTest(const FString&)
{
	FRushRecord Record;
	Record.Add({ { RecordRules::GetKey(EHordeKind::Bellwether), 42.f } }, false, TEXT("juniper"));
	FRushView View = FRushView::Make({ EHordeKind::Bellwether }, Record);
	if (!TestEqual(TEXT("Alle bossene i spillet har et kort"), View.Bosses.Num(), RushRules::GetBosses().Num())) { return false; }
	const FRushBossView* Met = View.Bosses.FindByPredicate([](const FRushBossView& Boss) { return Boss.bMet; });
	const FRushBossView* Unknown = View.Bosses.FindByPredicate([](const FRushBossView& Boss) { return !Boss.bMet; });
	if (!TestTrue(TEXT("En er moett, og en ikke"), Met && Unknown)) { return false; }
	TestTrue(TEXT("Tiden foelger med, ogsaa fra en runde som ikke ble klart"), Met->Best == 42.f && View.Best == 0.f);
	TestTrue(TEXT("En ukjent boss roepes ikke"), Unknown->Name == FString(StoryText::NotKnown));

	for (int32 Count = 1; Count <= 8; ++Count)
	{
		const RushDrawing::FCard Last = RushDrawing::GetCard(Count - 1, Count, 1920.f);
		TestTrue(TEXT("Alle kortene faar plass"), Last.Place.X + Last.Size.X <= 1821.f && Last.Size.X > 150.f);
	}
	TestTrue(TEXT("Start, ogsaa paa en bred skjerm"), RushDrawing::IsOverStart(1920.f, FVector2f(1500.f, 930.f)) && RushDrawing::IsOverStart(2560.f, FVector2f(2200.f, 930.f)) && !RushDrawing::IsOverStart(2560.f, FVector2f(1500.f, 930.f)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRushPageDoneTest, "Hordespill.BossRushSider.Resultatet", RushPageTest::Flags)
bool FRushPageDoneTest::RunTest(const FString&)
{
	const FName Bell = RecordRules::GetKey(EHordeKind::Bellwether);
	const FName Lantern = RecordRules::GetKey(EHordeKind::MotherLantern);
	FRushResult Result;
	Result.Before.Add({ { Bell, 42.f }, { Lantern, 78.f } }, true, TEXT("juniper"));
	Result.Times = { { EHordeKind::Bellwether, 40.f, true }, { EHordeKind::MotherLantern, 90.f, true } };
	Result.Total = 130.f;
	Result.bCleared = true;
	FRushDoneView View = FRushDoneView::Make(Result, 25);
	TestTrue(TEXT("Klart"), View.GetTitle() == FString(StoryText::EveryBoss) && View.Starlight == 25 && View.CountDefeated() == 2);
	TestTrue(TEXT("Bare den raskere er ny beste"), View.Rows[0].IsBest() && !View.Rows[1].IsBest() && View.Rows[1].GetLine() == StoryText::Best(78.f));
	TestTrue(TEXT("Rekorden aa slaa staar ved tiden"), View.GetTotalLine() == StoryText::Best(120.f));
	Result.bNewBest = true;
	TestTrue(TEXT("Ny beste runde"), FRushDoneView::Make(Result, 0).GetTotalLine() == FString(StoryText::NewBestRun));

	Result.bNewBest = Result.bCleared = false;
	Result.Times = { { EHordeKind::Bellwether, 40.f, true }, { EHordeKind::MotherLantern, 12.f, false } };
	View = FRushDoneView::Make(Result, 0);
	TestTrue(TEXT("Falt underveis"), View.GetTitle() == StoryText::BossesDefeated(1, 2) && View.Rows[1].GetLine() == FString(StoryText::NotDefeated));
	Result.Times[1].Seconds = 0.f;
	TestTrue(TEXT("Kom aldri saa langt"), FRushDoneView::Make(Result, 0).Rows[1].GetLine() == FString(StoryText::NotReached));

	Result.Before.Bosses = 1;
	TestEqual(TEXT("Faerre bosser kan ikke sammenlignes"), FRushDoneView::Make(Result, 0).Before, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRushPageRunTest, "Hordespill.BossRushSider.Runden", RushPageTest::Flags)
bool FRushPageRunTest::RunTest(const FString&)
{
	FRushSim Sim;
	Sim.Start({ EHordeKind::Bellwether, EHordeKind::MotherLantern });
	const FRushRunView View = FRushRunView::Make(Sim);
	TestTrue(TEXT("Alle venter foer den foerste kommer"), View.Rows.Num() == 2 && View.Rows[0].State == ERushRow::Waiting && View.Rows[1].State == ERushRow::Waiting);
	TestTrue(TEXT("Panelet staar over en festet quest"), RushDrawing::GetRunHeight(FRushRunView::MostRows) <= StoryDrawing::GoalHeight);
	TArray<EHordeKind> Many;
	for (int32 Index = 0; Index < 7; ++Index) { Many.Add(Index % 2 ? EHordeKind::MotherLantern : EHordeKind::Bellwether); }
	Sim.Start(Many);
	TestEqual(TEXT("Listen blir aldri for lang"), FRushRunView::Make(Sim).Rows.Num(), FRushRunView::MostRows);
	return true;
}

#endif
