#include "../Evner/RainSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace RainTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Gaar en bue rundt origo. Share er hvor mye av runden hun gaar. Gir der hun stopper. */
	FVector2f Walk(FPuddleSim& Puddles, float Radius, float Share, int32 Fps)
	{
		constexpr float Speed = 620.f;
		const float Angular = Speed / Radius;
		const int32 Frames = FMath::CeilToInt32(UE_TWO_PI * Share / Angular * Fps);
		FVector2f Place(Radius, 0.f);
		for (int32 Frame = 0; Frame <= Frames; ++Frame)
		{
			const float Angle = Angular * Frame / Fps;
			Place = FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius;
			Puddles.Step(1.f / Fps, Place, true);
		}
		return Place;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRainRingTest, "Hordespill.Regn.SluttetRingBlirInnsjoe", RainTest::Flags)
bool FRainRingTest::RunTest(const FString&)
{
	using namespace RainTest;
	for (const int32 Fps : { 10, 30, 60, 240 })
	{
		FPuddleSim Puddles;
		const FVector2f Half = Walk(Puddles, 450.f, 0.6f, Fps);
		TestEqual(TEXT("En halv runde er ingen ring"), Puddles.FindRing(Half), static_cast<int32>(INDEX_NONE));
		TestFalse(TEXT("Og kan ikke lukkes"), Puddles.Close(Half));
		Puddles.Reset();
		const FVector2f End = Walk(Puddles, 450.f, 0.99f, Fps);
		TestTrue(TEXT("Hele runden blir en innsjoe"), Puddles.Close(End));
		TestTrue(TEXT("Midten er inne"), Puddles.IsInLake(FVector2f(0.f, 0.f), 0.f));
		TestTrue(TEXT("Nesten ved kanten er inne"), Puddles.IsInLake(FVector2f(-380.f, 0.f), 0.f));
		TestFalse(TEXT("Utenfor er ute"), Puddles.IsInLake(FVector2f(-560.f, 0.f), 40.f));
		TestTrue(TEXT("Den som beroerer kanten, er med"), Puddles.IsInLake(FVector2f(-480.f, 0.f), 60.f));
		TestTrue(TEXT("Sirkelen dekker alt"), Puddles.GetLakeRadius() > 400.f && Puddles.GetLakeRadius() < 560.f);
		TestEqual(TEXT("Dammene er brukt opp"), Puddles.GetPuddles().Num(), 0);
		int32 Strikes = 0;
		for (int32 Frame = 0; Frame < Fps * 8; ++Frame) { Puddles.StepLake(1.f / Fps, [&Strikes]() { ++Strikes; }); }
		TestTrue(TEXT("Slaar i fast takt"), Strikes >= 12 && Strikes <= 13);
		TestFalse(TEXT("Toerker inn"), Puddles.HasLake());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRainPuddleTest, "Hordespill.Regn.DammeneFoelgerHenneOgToerker", RainTest::Flags)
bool FRainPuddleTest::RunTest(const FString&)
{
	using namespace RainTest;
	FPuddleSim Puddles;
	for (int32 Frame = 0; Frame < 600; ++Frame) { Puddles.Step(1.f / 60.f, FVector2f(0.f, 0.f), true); }
	TestTrue(TEXT("Staar hun stille, blir det ikke flere"), Puddles.GetPuddles().Num() <= 1);
	TestEqual(TEXT("Og ingen ring"), Puddles.FindRing(FVector2f(0.f, 0.f)), static_cast<int32>(INDEX_NONE));

	Puddles.Reset();
	FVector2f Place(0.f, 0.f);
	for (int32 Frame = 0; Frame < 60 * 12; ++Frame)
	{
		Place = FVector2f(620.f * Frame / 60.f, 0.f);
		Puddles.Step(1.f / 60.f, Place, true);
	}
	const int32 Usual = Puddles.GetPuddles().Num();
	TestTrue(TEXT("Et langt spor, men aldri flere enn taket"), Usual > 35 && Usual <= FPuddleSim::MaxPuddles);
	TestEqual(TEXT("Rett fram er ingen ring"), Puddles.FindRing(Place), static_cast<int32>(INDEX_NONE));
	for (int32 Frame = 0; Frame < 60 * 9; ++Frame) { Puddles.Step(1.f / 60.f, Place, false); }
	TestEqual(TEXT("Alle toerker"), Puddles.GetPuddles().Num(), 0);

	// Et hopp tvers over arenaen skal ikke lukke en ring.
	Puddles.Reset();
	Walk(Puddles, 450.f, 0.5f, 60);
	Puddles.Step(1.f / 60.f, FVector2f(450.f, 0.f), true);
	TestEqual(TEXT("Et hopp slutter ikke ringen"), Puddles.FindRing(FVector2f(450.f, 0.f)), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRainFrostTest, "Hordespill.Regn.FrostenKnuserUtoverOgSparerBosser", RainTest::Flags)
bool FRainFrostTest::RunTest(const FString&)
{
	FFrostSim Frost;
	TArray<FFrostSim::FFrozen> Wet;
	for (int32 Index = 0; Index < 300; ++Index) { Wet.Add({ Index, FVector2f(10.f * (300 - Index), 0.f), 0.f }); }
	Frost.Begin(FVector2f(0.f, 0.f), MoveTemp(Wet));
	TArray<int32> Order;
	float First = -1.f;
	float Time = 0.f;
	for (int32 Frame = 0; Frame < 120; ++Frame)
	{
		Time += 1.f / 60.f;
		Frost.Step(1.f / 60.f, [&](const FFrostSim::FFrozen& One)
		{
			if (First < 0.f) { First = Time; }
			Order.Add(One.Slot);
		});
	}
	const FFirstFrostSettings& Settings = Frost.GetSettings();
	TestEqual(TEXT("Alle knuses en gang"), Order.Num(), 300);
	TestTrue(TEXT("De staar i is foerst"), First >= Settings.FreezeTime);
	TestTrue(TEXT("Den naermeste foerst"), Order.Num() > 0 && Order[0] == 299);
	TestFalse(TEXT("Ferdig"), Frost.IsRunning());

	TestTrue(TEXT("En vanlig fiende knuses"), Settings.GetDamage(20.f, 1.f, false) > 20.f);
	TestTrue(TEXT("En stor mister mer"), Settings.GetDamage(300.f, 1.f, false) > Settings.GetDamage(20.f, 1.f, false));
	TestEqual(TEXT("En boss tar bare vanlig skade"), Settings.GetDamage(5000.f, 1.f, true), Settings.Damage);
	return true;
}

#endif
