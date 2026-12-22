#include "../Challenges/ChallengeSim.h"
#include "../Meny/SRegelPanel.h"
#include "../StoryUi/StoryDrawing.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEndlessRulesTest, "Hordespill.Storysider.ReglerIEndless", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FEndlessRulesTest::RunTest(const FString&)
{
	const TSharedRef<SRegelPanel> Rules = SNew(SRegelPanel, nullptr).Width(StoryDrawing::RulesWidth).RowHeight(StoryDrawing::RulesRowHeight);
	const float Bottom = StoryDrawing::RulesTop + static_cast<float>(Rules->ComputeDesiredSize(1.f).Y);
	TestFalse(TEXT("Reglene slutter over Start"), StoryDrawing::IsOverEndlessStart(1920.f, FVector2f(1400.f, Bottom)));
	TestTrue(TEXT("og Start ligger rett under"), StoryDrawing::IsOverEndlessStart(1920.f, FVector2f(1400.f, Bottom + 60.f)));

	TestFalse(TEXT("Start er markert foerst"), Rules->IsMarked());
	Rules->Enter(true);
	int32 Steps = 1;
	while (Rules->Move(-1)) { ++Steps; }
	TestEqual(TEXT("Opp gaar gjennom alle reglene"), Steps, ChallengeRules::Num);
	TestFalse(TEXT("og ut igjen til Start"), Rules->IsMarked());
	Rules->Enter(true);
	TestFalse(TEXT("Ned fra den nederste er Start"), Rules->Move(1));
	return true;
}

#endif
