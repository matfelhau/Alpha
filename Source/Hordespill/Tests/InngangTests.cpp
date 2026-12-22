#include "../Meny/Inngang.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace InngangTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInngangTest, "Hordespill.Inngang.FigurenVisesFoerReisen", InngangTest::Flags)
bool FInngangTest::RunTest(const FString&)
{
	for (const int32 Fps : { 10, 60, 240 })
	{
		FInngang Entrance;
		Entrance.Start();
		int32 Starts = 0;
		int32 Frames = 0;
		float Last = 0.f;
		for (; !Entrance.IsDone() && Frames < 10000; ++Frames)
		{
			if (Entrance.Tick(1.f / Fps)) { ++Starts; }
			TestTrue(TEXT("Kameraet staar til figuren er vist"), !Entrance.IsShowing() || Entrance.GetTravel() == 0.f);
			TestTrue(TEXT("Gaar aldri tilbake"), Entrance.GetProgress() >= Last);
			Last = Entrance.GetProgress();
		}
		TestEqual(TEXT("Reisen begynner en gang"), Starts, 1);
		TestTrue(TEXT("Hele tiden"), FMath::Abs(static_cast<float>(Frames) / Fps - InngangRegler::Show - InngangRegler::Travel) <= 2.01f / Fps);
		TestTrue(TEXT("Framme, og navnet er borte"), Entrance.GetProgress() == 1.f && Entrance.GetTravel() == 1.f && Entrance.GetShown() == 0.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInngangSkipTest, "Hordespill.Inngang.EtTrykkHopperTilReisen", InngangTest::Flags)
bool FInngangSkipTest::RunTest(const FString&)
{
	FInngang Entrance;
	Entrance.Start();
	Entrance.Tick(0.1f);
	Entrance.Skip();
	TestTrue(TEXT("Trykket som startet runden, teller ikke"), Entrance.IsShowing());
	Entrance.Tick(0.3f);
	TestTrue(TEXT("Navnet er helt synlig"), Entrance.GetShown() == 1.f && Entrance.IsPosing());
	Entrance.Skip();
	TestTrue(TEXT("Reisen begynner i neste rute"), Entrance.Tick(0.1f) && !Entrance.IsShowing());
	TestTrue(TEXT("Navnet toner ut og blinker ikke bort"), Entrance.GetShown() == 1.f);
	Entrance.Tick(0.5f);
	const float Travel = Entrance.GetTravel();
	Entrance.Skip();
	TestTrue(TEXT("Selve reisen kan ikke hoppes over"), Entrance.GetTravel() == Travel && Travel > 0.f && !Entrance.IsDone());

	Entrance.Start();
	TestTrue(TEXT("Neste runde begynner forfra"), Entrance.IsShowing() && Entrance.GetProgress() == 0.f);
	Entrance.Tick(5.f);
	TestTrue(TEXT("Et langt hakk korter ikke ned reisen"), Entrance.GetTravel() == 0.f && !Entrance.IsDone());
	return true;
}

#endif
