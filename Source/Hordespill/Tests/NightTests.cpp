#include "../Evner/NightSim.h"
#include "../HordeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace NightTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Origin(0.f, 0.f);

	int32 Strike(FHordeSim& Horde, FNightfallSim& Night, int32 Fps)
	{
		int32 Hits = 0;
		for (int32 Frame = 0; Frame < Fps; ++Frame)
		{
			Night.Step(1.f / Fps, [&](FNightfallSim::FFan& Fan, float Reach)
			{
				Horde.HitInCircle(Fan.Center, Reach, 1.f, 0.f, EHordeEffect::Echo, Fan.Struck,
					[&Fan](const FVector2f& Offset, float EnemyRadius) { return FNightfallSim::IsInFan(Fan, Offset, EnemyRadius); }, [&Hits](const FHordeSimHit&) { ++Hits; });
			});
		}
		return Hits;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNightFanTest, "Hordespill.Natt.ViftenTrefferForanEnGang", NightTest::Flags)
bool FNightFanTest::RunTest(const FString&)
{
	using namespace NightTest;
	for (const int32 Fps : { 5, 30, 60, 240 })
	{
		FHordeSim Horde(1);
		Horde.AddEnemy(FVector2f(200.f, 0.f));
		Horde.AddEnemy(FVector2f(380.f, 60.f));
		Horde.AddEnemy(FVector2f(-250.f, 0.f));
		Horde.AddEnemy(FVector2f(900.f, 0.f));
		FNightfallSim Night;
		Night.Launch(Origin, FVector2f(1.f, 0.f), 1.f);
		TestEqual(TEXT("De to foran, en gang hver"), Strike(Horde, Night, Fps), 2);
		TestTrue(TEXT("De faar et ekko"), Horde.HasEffect(0, EHordeEffect::Echo) && Horde.HasEffect(1, EHordeEffect::Echo));
		TestFalse(TEXT("Ikke den bak"), Horde.HasEffect(2, EHordeEffect::Echo));
		TestEqual(TEXT("Viften er borte"), Night.GetFans().Num(), 0);
		Night.LaunchHelper(Origin, 1.f);
		TestEqual(TEXT("Hjelperen slaar hele veien rundt"), Strike(Horde, Night, Fps), 3);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNightBorrowTest, "Hordespill.Natt.SpartSkadeDoblesOgTreffesSamlet", NightTest::Flags)
bool FNightBorrowTest::RunTest(const FString&)
{
	FBorrowSim Borrow;
	TestFalse(TEXT("Sparer ikke fra start"), Borrow.IsSaving());
	Borrow.Begin();
	Borrow.Save(3, 10.f);
	Borrow.Save(3, 10.f);
	Borrow.Save(7, 5.f);
	TestEqual(TEXT("Doblet, og lagt sammen"), Borrow.GetSaved(3), 40.f);
	TestEqual(TEXT("Alt til sammen"), Borrow.GetTotal(), 50.f);
	for (int32 Frame = 0; Frame < 60 * 6; ++Frame) { Borrow.Step(1.f / 60.f); }
	TestFalse(TEXT("Fem sekunder"), Borrow.IsSaving());
	TestEqual(TEXT("Det sparte staar til Midnight"), Borrow.GetTotal(), 50.f);

	TBitArray<> Alive;
	Alive.Init(false, FHordeSim::MaxSlots);
	Alive[7] = true;
	Borrow.Forget(Alive);
	TestEqual(TEXT("En ny fiende paa samme plass arver ingenting"), Borrow.GetSaved(3), 0.f);
	TestEqual(TEXT("De levende staar"), Borrow.GetTotal(), 10.f);

	Borrow.Begin();
	const TArray<float> All = Borrow.TakeAll();
	TestEqual(TEXT("Midnight gir det som var spart"), All[7], 10.f);
	TestEqual(TEXT("Og toemmer"), Borrow.GetTotal(), 0.f);
	TestFalse(TEXT("Sparingen er over"), Borrow.IsSaving());
	return true;
}

#endif
