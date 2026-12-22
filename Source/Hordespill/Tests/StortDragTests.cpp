#include "../Meny/Lag/StortDrag.h"
#include "../PickupSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace StortDragTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr float Frame = 1.f / 60.f;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSugAltTest, "Hordespill.StortDrag.AltPaaBakkenKommerInn", StortDragTest::Flags)
bool FSugAltTest::RunTest(const FString&)
{
	for (const float Fps : { 30.f, 60.f, 144.f })
	{
		FPickupSim Sim;
		TArray<FPickup> Collected;
		int32 Dropped = 0;
		for (int32 Index = 0; Index < 300; ++Index)
		{
			const float Angle = Index * 2.4f;
			Sim.Drop(EPickupType::Exp, FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * (400.f + 8.f * Index), 1 + Index % 3);
			Dropped += 1 + Index % 3;
		}
		for (int32 Step = 0; Step < Fps; ++Step) { Sim.Step(1.f / Fps, FVector2f(0.f, 0.f), true, Collected); }
		TestEqual(TEXT("Ingen er naer nok av seg selv"), Collected.Num(), 0);
		TestEqual(TEXT("Alle kalles"), Sim.PullAll(), 300);
		// Det som faller etterpaa, blir liggende.
		Sim.Drop(EPickupType::Exp, FVector2f(2000.f, 0.f), 50);
		int32 Steps = 0;
		while (Sim.IsPullingAll() && Steps < 5.f * Fps)
		{
			Sim.Step(1.f / Fps, FVector2f(0.f, 0.f), true, Collected);
			++Steps;
		}
		int32 Got = 0;
		for (const FPickup& Item : Collected) { Got += Item.Value; }
		TestEqual(TEXT("Hele verdien kommer fram"), Got, Dropped);
		TestTrue(TEXT("Paa under to sekunder"), Steps < 2.f * Fps);
		TestEqual(TEXT("Det nye ligger igjen"), Sim.Num(), 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSugAvbruttTest, "Hordespill.StortDrag.SlutterNaarHunDoer", StortDragTest::Flags)
bool FSugAvbruttTest::RunTest(const FString&)
{
	FPickupSim Sim;
	TArray<FPickup> Collected;
	Sim.Drop(EPickupType::Exp, FVector2f(2000.f, 0.f), 1);
	for (int32 Step = 0; Step < 60; ++Step) { Sim.Step(StortDragTest::Frame, FVector2f(0.f, 0.f), true, Collected); }
	Sim.PullAll();
	Sim.Step(StortDragTest::Frame, FVector2f(0.f, 0.f), true, Collected);
	Sim.Step(StortDragTest::Frame, FVector2f(0.f, 0.f), false, Collected);
	TestFalse(TEXT("Ferdig"), Sim.IsPullingAll());
	for (int32 Step = 0; Step < 120; ++Step) { Sim.Step(StortDragTest::Frame, FVector2f(0.f, 0.f), true, Collected); }
	TestEqual(TEXT("Den blir liggende"), Sim.Num(), 1);
	TestEqual(TEXT("Tomt gir ingenting"), FPickupSim().PullAll(), 0);
	Sim.PullAll();
	Sim.Reset();
	TestFalse(TEXT("Ny runde"), Sim.IsPullingAll());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStortTallTest, "Hordespill.StortDrag.TellesOppOgBlirBorte", StortDragTest::Flags)
bool FStortTallTest::RunTest(const FString&)
{
	using namespace StortDragTest;
	FStortDrag Pull;
	int32 Before = 0;
	bool bRising = true;
	for (int32 Step = 0; Step < 60; ++Step)
	{
		Pull.Update(Frame, 20, 500, true);
		bRising &= Pull.GetNumber() >= Before && Pull.GetNumber() <= Pull.GetTotal();
		Before = Pull.GetNumber();
	}
	TestTrue(TEXT("Teller bare oppover"), bRising);
	TestTrue(TEXT("Vises med en gang alt suges inn"), Pull.IsBig() && Pull.GetShown() == 1.f);
	TestEqual(TEXT("Hele summen"), Pull.GetTotal(), 1200);
	for (int32 Step = 0; Step < 60; ++Step) { Pull.Update(Frame, 0, 500, false); }
	TestEqual(TEXT("Tallet er framme foer det blir borte"), Pull.GetNumber(), 1200);
	TestEqual(TEXT("Og staar der fortsatt"), Pull.GetShown(), 1.f);
	for (int32 Step = 0; Step < 60; ++Step) { Pull.Update(Frame, Step % 6 == 0 ? 1 : 0, 500, false); }
	TestTrue(TEXT("Vanlig plukking holder det ikke i live"), !Pull.IsBig() && Pull.GetShown() == 0.f);
	Pull.Update(Frame, 30, 500, true);
	TestEqual(TEXT("Det neste begynner paa nytt"), Pull.GetTotal(), 30);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVanligPlukkTest, "Hordespill.StortDrag.VanligPlukkingGirIkkeTall", StortDragTest::Flags)
bool FVanligPlukkTest::RunTest(const FString&)
{
	using namespace StortDragTest;
	FStortDrag Pull;
	bool bEver = false;
	// Jevnt med krystaller i et minutt, paa et nivaa som trenger mye.
	for (int32 Step = 0; Step < 3600; ++Step)
	{
		Pull.Update(Frame, Step % 3 == 0 ? 1 : 0, 100, false);
		bEver |= Pull.IsBig();
	}
	TestFalse(TEXT("Jevn plukking"), bEver);
	Pull.Reset();
	for (int32 Step = 0; Step < 30; ++Step) { Pull.Update(Frame, 6, 100, false); }
	TestTrue(TEXT("En stor haug paa et halvt sekund"), Pull.IsBig());
	FStortDrag Early;
	for (int32 Step = 0; Step < 30; ++Step) { Early.Update(Frame, 1, 5, false); }
	TestFalse(TEXT("Lite EXP tidlig i runden"), Early.IsBig());
	return true;
}

#endif
