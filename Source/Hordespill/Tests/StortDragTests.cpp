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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSugDiagonalTest, "Hordespill.StortDrag.RekkerFristenOverHeleArenaen", StortDragTest::Flags)
bool FSugDiagonalTest::RunTest(const FString&)
{
	for (const float Fps : { 20.f, 60.f, 144.f })
	{
		FPickupSim Sim;
		TArray<FPickup> Collected;
		const FVector2f Player(2800.f, 2800.f);
		Sim.Drop(EPickupType::Exp, FVector2f(-2800.f, -2800.f), 1);
		for (int32 Step = 0; Step < Fps; ++Step) { Sim.Step(1.f / Fps, Player, true, Collected); }
		// En til midt i hoppet sitt.
		Sim.Drop(EPickupType::Exp, FVector2f(-2800.f, -2800.f), 1);
		Sim.PullAll();
		int32 Steps = 0;
		while (Sim.IsPullingAll() && Steps < 5.f * Fps)
		{
			Sim.Step(1.f / Fps, Player, true, Collected);
			++Steps;
		}
		TestEqual(TEXT("Begge kom"), Collected.Num(), 2);
		TestTrue(TEXT("Innen fristen"), Steps / Fps <= FPickupSim::PullAllSeconds + 2.f / Fps);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLodestoneSjeldenTest, "Hordespill.StortDrag.LodestoneErLikeSjeldenIStorHorde", StortDragTest::Flags)
bool FLodestoneSjeldenTest::RunTest(const FString&)
{
	// Ett drap i sekundet, og tretti.
	for (const int32 Kills : { 1, 30 })
	{
		FLodestoneDrop Drops(7);
		int32 Count = 0;
		float First = 0.f;
		float Taken = 0.f;
		bool bTooSoon = false;
		for (int32 Second = 0; Second < 900; ++Second)
		{
			Drops.Step(1.f);
			for (int32 Kill = 0; Kill < Kills; ++Kill)
			{
				if (!Drops.TryDrop()) { continue; }
				if (Count++ == 0) { First = Second; }
				else { bTooSoon |= Second - Taken < FLodestoneDrop::NextMin - 2.f; }
				TestFalse(TEXT("Aldri to samtidig"), Drops.TryDrop());
				Drops.NotifyTaken();
				Taken = Second;
			}
		}
		TestTrue(TEXT("Den foerste kommer tidlig"), First >= FLodestoneDrop::FirstMin - 2.f && First <= FLodestoneDrop::FirstMax + 1.f);
		TestFalse(TEXT("Tid mellom dem"), bTooSoon);
		TestTrue(TEXT("Noen faa paa et kvarter"), Count >= 6 && Count <= 12);
	}
	FLodestoneDrop Left(3);
	Left.SetWait(0.f);
	TestTrue(TEXT("Faller"), Left.TryDrop());
	for (int32 Second = 0; Second < 900; ++Second) { Left.Step(1.f); }
	TestFalse(TEXT("Ingen ny mens den ligger der"), Left.TryDrop());
	Left.Reset();
	TestFalse(TEXT("Ny runde"), Left.IsOnGround());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLodestoneTasTest, "Hordespill.StortDrag.LodestoneMaaHentes", StortDragTest::Flags)
bool FLodestoneTasTest::RunTest(const FString&)
{
	FPickupSim Sim;
	TArray<FPickup> Collected;
	for (int32 Index = 0; Index < FPickupSim::MaxItems; ++Index) { Sim.Drop(EPickupType::Exp, FVector2f(-2500.f, -2500.f), 1); }
	Sim.Drop(EPickupType::Lodestone, FVector2f(900.f, 0.f), 1);
	TestEqual(TEXT("Faar plass naar det er fullt"), Sim.Num(), FPickupSim::MaxItems + 1);
	TestEqual(TEXT("Kaller bare paa EXP"), Sim.PullAll(), FPickupSim::MaxItems);
	for (int32 Step = 0; Step < 180; ++Step) { Sim.Step(StortDragTest::Frame, FVector2f(0.f, 0.f), true, Collected); }
	TestEqual(TEXT("Steinen ligger igjen"), Sim.Num(), 1);
	Collected.Reset();
	for (int32 Step = 0; Step < 60; ++Step) { Sim.Step(StortDragTest::Frame, FVector2f(850.f, 0.f), true, Collected); }
	TestTrue(TEXT("Tas naar hun gaar bort til den"), Collected.Num() == 1 && Collected[0].Type == EPickupType::Lodestone);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnRuteTest, "Hordespill.StortDrag.FoersteOgSisteTellerMed", StortDragTest::Flags)
bool FEnRuteTest::RunTest(const FString&)
{
	using namespace StortDragTest;
	FStortDrag Once;
	Once.Update(Frame, 7, 500, true);
	Once.Update(Frame, 0, 500, false);
	TestTrue(TEXT("Alt i en eneste rute"), Once.IsBig() && Once.GetTotal() == 7);
	FStortDrag Late;
	Late.Update(Frame, 7, 500, true);
	for (int32 Step = 0; Step < 90; ++Step) { Late.Update(Frame, 0, 500, true); }
	Late.Update(Frame, 5, 500, true);
	Late.Update(Frame, 0, 500, false);
	TestEqual(TEXT("Den siste kom lenge etter"), Late.GetTotal(), 12);
	TestEqual(TEXT("Og tallet staar"), Late.GetShown(), 1.f);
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
