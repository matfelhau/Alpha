#include "../Goals/GoalSim.h"
#include "../Story/StoryBook.h"
#include "../Story/StorySim.h"
#include "../StoryUi/StoryDrawing.h"
#include "../StoryUi/StoryMap.h"
#include "../StoryUi/StoryText.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace StoryPageTest { constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter; }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryPageChapterTest, "Hordespill.Storysider.Kapitlet", StoryPageTest::Flags)
bool FStoryPageChapterTest::RunTest(const FString&)
{
	FStoryBook Book;
	FStoryChapterView View = FStoryChapterView::Make(Book, 0);
	const FStoryChapter& Data = *StoryData::FindChapter(0);
	if (!TestTrue(TEXT("Alle rundene er med"), View.Rounds.Num() == Data.Runs.Num() && View.Rounds.Num() == 4)) { return false; }
	TestTrue(TEXT("Bare den foerste er aapen"), View.Number == 1 && View.Rounds[0].bOpen && !View.Rounds[1].bOpen && View.GetNext() == 0);
	TestEqual(TEXT("En laast runde kan ikke velges"), View.Move(0, 1), 0);
	TestFalse(TEXT("Den tredje stjernen har en tekst"), View.Rounds[0].ThirdStar.IsEmpty());

	Book.Finish(0, 0, StoryStars::All, 240.f);
	Book.Finish(0, 1, StoryStars::Cleared, 280.f);
	View = FStoryChapterView::Make(Book, 0);
	TestEqual(TEXT("Den foerste som ikke er klart, staar markert"), View.GetNext(), 2);
	TestTrue(TEXT("To av fire er klart"), View.CountCleared() == 2 && View.GetProgress() == 0.5f && !View.IsComplete());
	TestTrue(TEXT("Stjernene foelger med"), View.Rounds[0].Stars == StoryStars::All && View.Rounds[1].Stars == StoryStars::Cleared);
	TestTrue(TEXT("Opp og ned"), View.Move(2, -1) == 1 && View.Move(1, 1) == 2 && View.Move(2, 1) == 2 && View.Move(0, -1) == 0);

	Book.Finish(0, 2, StoryStars::Cleared, 200.f);
	Book.Finish(0, 3, StoryStars::Cleared, 200.f);
	View = FStoryChapterView::Make(Book, 0);
	TestTrue(TEXT("Alt klart, og da begynner man oeverst"), View.IsComplete() && View.GetProgress() == 1.f && View.GetNext() == 0);
	TestEqual(TEXT("Et kapittel som ikke finnes, er tomt"), FStoryChapterView::Make(Book, 99).Rounds.Num(), 0);

	const FStoryChapterView Empty;
	TestTrue(TEXT("Uten runder er ingenting klart"), !Empty.IsComplete() && Empty.GetProgress() == 0.f && Empty.GetNext() == 0 && Empty.Move(0, 1) == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryPageEndlessTest, "Hordespill.Storysider.Endless", StoryPageTest::Flags)
bool FStoryPageEndlessTest::RunTest(const FString&)
{
	TestFalse(TEXT("Laast for en ny spiller"), FEndlessView::IsOpen(false, 0));
	TestTrue(TEXT("Aapen etter kapittel 1"), FEndlessView::IsOpen(true, 0));
	TestTrue(TEXT("Aapen for den som har spilt foer"), FEndlessView::IsOpen(false, 1));

	FGoalFacts Facts;
	FEndlessView View = FEndlessView::Make(Facts);
	if (!TestTrue(TEXT("Merkene er maalene for lengste runde"), View.Marks.Num() >= 2)) { return false; }
	int32 Reward = 0;
	for (const FGoal& Goal : GoalRules::GetGoals()) { if (Goal.Measure == EGoalMeasure::LongestRun && Reward == 0) { Reward = Goal.Starlight; } }
	TestTrue(TEXT("Foerste beloenning er den samme som i Milestones"), View.GetNext() == &View.Marks[0] && View.Marks[0].Starlight == Reward);
	TestEqual(TEXT("Tom linje"), View.GetFill(), 0.f);

	Facts.LongestRun = (View.Marks[0].Seconds + View.Marks[1].Seconds) * 0.5f;
	View = FEndlessView::Make(Facts);
	TestTrue(TEXT("Det foerste er naadd"), View.Marks[0].bReached && View.GetNext() == &View.Marks[1]);
	TestEqual(TEXT("Linjen staar midt mellom merkene"), View.GetFill(), 1.5f / View.Marks.Num(), 0.001f);

	Facts.LongestRun = 86400.f;
	View = FEndlessView::Make(Facts);
	TestTrue(TEXT("Alt naadd"), !View.GetNext() && View.GetFill() == 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryPageGoalTest, "Hordespill.Storysider.MaaletIRunden", StoryPageTest::Flags)
bool FStoryPageGoalTest::RunTest(const FString&)
{
	for (int32 Index = 0; Index < StoryData::FindChapter(0)->Runs.Num(); ++Index)
	{
		const FStoryRun& Run = *StoryData::FindRun(0, Index);
		FStorySim Sim;
		Sim.Start(0, Index, Run);
		const FRunGoalView View = FRunGoalView::Make(Sim);
		TestTrue(TEXT("Navnet og maalet"), View.Name == FString(Run.Name) && View.Goal == FString(Run.Goal));
		TestEqual(TEXT("Ruter bare for det som ligger ute i enga"), View.Total, Run.Places.Num());
		TestTrue(TEXT("Frist bare naar runden har en"), (View.Left >= 0.f) == (Run.Seconds > 0.f));
	}
	TestTrue(TEXT("Uten runde vises ingenting"), FRunGoalView::Make(FStorySim()).Name.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryPageDoneTest, "Hordespill.Storysider.Resultatet", StoryPageTest::Flags)
bool FStoryPageDoneTest::RunTest(const FString&)
{
	const FStoryDoneView Round = FStoryDoneView::Make(0, 1, StoryStars::Cleared | StoryStars::NoFall, false, 60);
	TestTrue(TEXT("En vanlig runde viser navnet, stjernene og Starlight"), Round.Title == FString(StoryData::FindRun(0, 1)->Name) && Round.Stars == 3 && Round.Starlight == 60);
	TestTrue(TEXT("Figuren kommer ikke foer kapitlet er ferdig"), Round.RewardId.IsNone());
	const FStoryDoneView Last = FStoryDoneView::Make(0, 3, StoryStars::All, true, 360);
	TestTrue(TEXT("Den siste gir slutten og figuren"), Last.Title == FString(StoryData::FindChapter(0)->Ending) && Last.RewardId == FName(StoryData::FindChapter(0)->Figure));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryPageMouseTest, "Hordespill.Storysider.Musa", StoryPageTest::Flags)
bool FStoryPageMouseTest::RunTest(const FString&)
{
	using namespace StoryDrawing;
	TestEqual(TEXT("Story"), FindPlay(FVector2f(400.f, 500.f)), 0);
	TestEqual(TEXT("Endless"), FindPlay(FVector2f(1200.f, 100.f)), 1);
	TestEqual(TEXT("Boss Rush"), FindPlay(FVector2f(1200.f, 360.f)), 2);
	TestEqual(TEXT("Training Ground"), FindPlay(FVector2f(1200.f, 700.f)), 3);
	TestEqual(TEXT("Mellom feltene er det tomt"), FindPlay(FVector2f(1200.f, 236.f)), static_cast<int32>(INDEX_NONE));
	TestTrue(TEXT("Opp og ned gaar gjennom alle fire"), MovePlay(0, 0, 1) == 1 && MovePlay(1, 0, 1) == 2 && MovePlay(3, 0, 1) == 3 && MovePlay(0, 0, -1) == 0);
	TestTrue(TEXT("Til siden"), MovePlay(0, 1, 0) == 1 && MovePlay(2, 1, 0) == 2 && MovePlay(2, -1, 0) == 0);
	TestEqual(TEXT("Andre runde"), FindChapter(FVector2f(500.f, 580.f), 4), 1);
	TestEqual(TEXT("Start"), FindChapter(FVector2f(300.f, 980.f), 4), StartPart);
	TestEqual(TEXT("Mellom rundene"), FindChapter(FVector2f(500.f, 514.f), 4), static_cast<int32>(INDEX_NONE));
	TestTrue(TEXT("Start i Endless, ogsaa paa en bred skjerm"), IsOverEndlessStart(1920.f, FVector2f(1400.f, 980.f)) && IsOverEndlessStart(2560.f, FVector2f(2000.f, 980.f)) && !IsOverEndlessStart(2560.f, FVector2f(1400.f, 980.f)));
	TestTrue(TEXT("Knappene paa resultatet"), FindDone(FVector2f(300.f, 900.f)) == 0 && FindDone(FVector2f(700.f, 900.f)) == 1 && FindDone(FVector2f(535.f, 900.f)) == INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryPageTextTest, "Hordespill.Storysider.Tekst", StoryPageTest::Flags)
bool FStoryPageTextTest::RunTest(const FString&)
{
	TestTrue(TEXT("Klokken"), StoryText::Clock(866.4f) == FString(TEXT("14:26")) && StoryText::Clock(-3.f) == FString(TEXT("0:00")));
	TestTrue(TEXT("Siste sekund vises helt ut"), StoryText::Left(0.2f) == FString(TEXT("0:01 left")));
	TestTrue(TEXT("Hele minutter skrives som ord"), StoryText::Under(240.f) == FString(TEXT("Under 4 minutes")) && StoryText::Under(210.f) == FString(TEXT("Under 3:30")));
	TestTrue(TEXT("Kapitlet med bokstaver"), StoryText::ChapterInWords(1) == FString(TEXT("Chapter One")) && StoryText::ChapterInWords(9) == FString(TEXT("Chapter 9")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryPageMapTest, "Hordespill.Storysider.Kartet", StoryPageTest::Flags)
bool FStoryPageMapTest::RunTest(const FString&)
{
	const TArray<FStoryChapter>& Chapters = StoryData::GetChapters();
	const int32 Made = Chapters.Num();
	FStoryBook Book;
	FStoryMapView View = FStoryMapView::Make(Book);
	if (!TestTrue(TEXT("Alltid minst fem steder"), View.Places.Num() == FMath::Max(Made, FStoryMapView::LeastPlaces))) { return false; }
	TestTrue(TEXT("Bare det foerste er aapent"), View.Current == 0 && View.IsOpen(0) && !View.IsOpen(1) && !View.IsOpen(-1) && !View.IsOpen(99));
	TestTrue(TEXT("Det foerste viser hva som er neste"), View.Places[0].Title == Chapters[0].Name && View.Places[0].Next == Chapters[0].Runs[0].Name && View.Places[0].MostStars == Chapters[0].Runs.Num() * StoryStars::PerRun);
	for (int32 Index = Made; Index < View.Places.Num(); ++Index)
	{
		const FMapPlaceView& Place = View.Places[Index];
		TestTrue(TEXT("Kapitler som ikke finnes, roeper ingenting"), !Place.IsMade() && Place.Next.IsEmpty() && !Place.bOpen && Place.Number == Index + 1 && View.GetLine(Index) == FString(StoryText::ComesLater));
	}
	TestTrue(TEXT("Utenfor kartet er linjen tom"), View.GetLine(-1).IsEmpty() && View.GetLine(99).IsEmpty());

	Book.Finish(0, 0, StoryStars::All, 240.f);
	View = FStoryMapView::Make(Book);
	TestTrue(TEXT("Stjernene og neste runde foelger med"), View.Places[0].Stars == 3 && !View.Places[0].bDone && View.GetLine(0) == StoryText::NextRound(Chapters[0].Runs[1].Name));
	for (int32 Run = 1; Run < Chapters[0].Runs.Num(); ++Run) { Book.Finish(0, Run, StoryStars::Cleared, 200.f); }
	View = FStoryMapView::Make(Book);
	TestTrue(TEXT("Et ferdig kapittel har hake og kan spilles igjen"), View.Places[0].bDone && View.IsOpen(0) && View.Places[0].Next.IsEmpty() && View.GetLine(0) == FString(StoryText::ChapterCleared));

	FMapPlaceView Shut;
	Shut.Number = 2;
	Shut.Title = TEXT("Test");
	FStoryMapView Later;
	Later.Places = { FMapPlaceView(), Shut };
	TestTrue(TEXT("Et laast kapittel sier hva som aapner det"), Later.GetLine(1) == StoryText::FinishChapter(1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryPageMapMoveTest, "Hordespill.Storysider.KartetStyring", StoryPageTest::Flags)
bool FStoryPageMapMoveTest::RunTest(const FString&)
{
	using namespace StoryMap;
	TestTrue(TEXT("Til siden stopper i endene"), Move(0, -1, 0, 5) == 0 && Move(0, 1, 0, 5) == 1 && Move(4, 1, 0, 5) == 4 && Move(4, -1, 0, 5) == 3);
	TestTrue(TEXT("Opp og ned gaar dit naboen ligger"), Move(0, 0, -1, 5) == 1 && Move(0, 0, 1, 5) == 0 && Move(1, 0, 1, 5) == 2 && Move(1, 0, -1, 5) == 1 && Move(4, 0, 1, 5) == 3);
	for (const int32 Count : { 1, 5, 8 })
	{
		for (const float Width : { 1920.f, 2560.f })
		{
			for (int32 Place = 0; Place < Count; ++Place)
			{
				const FSpot Spot = GetSpot(Place, Count, true, Width);
				TestEqual(TEXT("Musa treffer stedet"), Find(Spot.Center, Count, 0, Width), Place);
				TestTrue(TEXT("Stedet er paa skjermen, med plass til navnet"), Spot.Center.X - Spot.Reach > 0.f && Spot.Center.X + Spot.Reach < Width && Spot.Center.Y - Spot.Reach > 0.f && Spot.Center.Y + Spot.Reach < 900.f);
			}
		}
	}
	const FSpot First = GetSpot(0, 5, false, 1920.f);
	TestEqual(TEXT("Hjoernet av ruta rundt er utenfor"), Find(First.Center + FVector2f(0.8f * First.Reach, -0.8f * First.Reach), 5, 1, 1920.f), static_cast<int32>(INDEX_NONE));
	return true;
}

#endif
