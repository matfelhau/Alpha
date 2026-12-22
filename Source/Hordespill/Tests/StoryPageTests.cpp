#include "../Goals/GoalSim.h"
#include "../StoryUi/StoryDrawing.h"
#include "../StoryUi/StorySample.h"
#include "../StoryUi/StoryText.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace StoryPageTest { constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter; }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryPageChapterTest, "Hordespill.Storysider.Kapitlet", StoryPageTest::Flags)
bool FStoryPageChapterTest::RunTest(const FString&)
{
	FStoryChapterView View = StorySample::GetChapter();
	TestEqual(TEXT("Den foerste som ikke er klart, staar markert"), View.GetNext(), 2);
	TestTrue(TEXT("To av fire er klart"), View.CountCleared() == 2 && View.GetProgress() == 0.5f && !View.IsComplete());
	TestEqual(TEXT("Opp gaar til forrige"), View.Move(2, -1), 1);
	TestEqual(TEXT("En laast runde kan ikke velges"), View.Move(2, 1), 2);
	TestEqual(TEXT("Oeverst blir den staaende"), View.Move(0, -1), 0);

	View.Rounds[3].bOpen = true;
	TestEqual(TEXT("Aapen kan den velges"), View.Move(2, 1), 3);
	for (FStoryRoundView& Round : View.Rounds) { Round.Stars |= static_cast<uint8>(EStoryStar::Cleared); }
	TestTrue(TEXT("Alt klart"), View.IsComplete() && View.GetProgress() == 1.f);
	TestEqual(TEXT("Da begynner man oeverst"), View.GetNext(), 0);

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryPageMouseTest, "Hordespill.Storysider.Musa", StoryPageTest::Flags)
bool FStoryPageMouseTest::RunTest(const FString&)
{
	using namespace StoryDrawing;
	TestEqual(TEXT("Story"), FindPlay(FVector2f(400.f, 500.f)), 0);
	TestEqual(TEXT("Endless"), FindPlay(FVector2f(1200.f, 100.f)), 1);
	TestEqual(TEXT("Under Endless er det tomt"), FindPlay(FVector2f(1200.f, 500.f)), static_cast<int32>(INDEX_NONE));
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
	TestTrue(TEXT("Kapitlet med bokstaver"), StoryText::ChapterInWords(1) == FString(TEXT("Chapter One")) && StoryText::ChapterInWords(9) == FString(TEXT("Chapter 9")));
	return true;
}

#endif
