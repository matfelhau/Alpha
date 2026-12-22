#include "../Meny/GrafikkSammenlign.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GrafikkTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrafikkplanTest, "Hordespill.Grafikk.Rekkefoelge", GrafikkTest::Flags)
bool FGrafikkplanTest::RunTest(const FString&)
{
	using EStep = FGrafikkplan::EStep;
	FGrafikkplan Plan;
	int32 Levels = 0;
	int32 Images = 0;
	int32 Finished = 0;
	bool bPending = false;
	for (int32 Frame = 0; Frame < 5000; ++Frame)
	{
		// Hver kvalitet har sin egen fart.
		const float Speed = 240.f - 40.f * Plan.GetLevel();
		// Bildet kommer en rute etter at det ble bestilt.
		if (bPending) { Plan.AddImage(); }
		bPending = false;
		switch (Plan.Update(1.f / Speed))
		{
		case EStep::SetLevel: TestEqual(TEXT("En om gangen, nedenfra"), Plan.GetLevel(), Levels++); break;
		case EStep::TakeImage: ++Images; bPending = Plan.GetLevel() != 2; break;
		case EStep::Finish: ++Finished; break;
		default: break;
		}
	}
	TestTrue(TEXT("Alle er proevd, ogsaa naar et bilde uteblir"), Plan.IsDone() && Levels == FGrafikkplan::NumLevels && Images == FGrafikkplan::NumLevels);
	TestEqual(TEXT("Ferdig en gang"), Finished, 1);
	for (int32 Level = 0; Level < FGrafikkplan::NumLevels; ++Level) { TestTrue(TEXT("Maaler farten til hver"), FMath::Abs(Plan.GetFps(Level) - (240 - 40 * Level)) <= 2); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrafikkvalgTest, "Hordespill.Grafikk.Valg", GrafikkTest::Flags)
bool FGrafikkvalgTest::RunTest(const FString&)
{
	FGrafikkvalg Choice;
	Choice.Change(0, -1);
	TestEqual(TEXT("Hopper over den til hoeyre"), Choice.Sides[0], 2);
	Choice.Change(1, -1);
	TestEqual(TEXT("Hopper over den til venstre"), Choice.Sides[1], 1);
	Choice.SetLine(-3.f);
	TestTrue(TEXT("Venstre side er alltid synlig"), Choice.Line > 0.f);
	Choice.SetLine(3.f);
	TestTrue(TEXT("Hoeyre ogsaa"), Choice.Line < 1.f);
	return true;
}

#endif
