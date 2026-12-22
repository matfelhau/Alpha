#include "../Evner/BlazeSim.h"
#include "../HordeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace BlazeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Origin(0.f, 0.f);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBlazeDashTest, "Hordespill.Brann.RushetErLikeLangtOgTennerDemHunPasserer", BlazeTest::Flags)
bool FBlazeDashTest::RunTest(const FString&)
{
	using namespace BlazeTest;
	const FDashSettings Settings;
	for (const int32 Fps : { 10, 30, 60, 240 })
	{
		FHordeSim Horde(1);
		Horde.AddEnemy(FVector2f(Settings.Distance * 0.5f, 60.f), EHordeKind::Thornback);
		Horde.AddEnemy(FVector2f(Settings.Distance * 0.5f, 600.f), EHordeKind::Thornback);
		TBitArray<> Passed;
		Passed.Init(false, FHordeSim::MaxSlots);
		FDashSim Dash;
		Dash.Begin(FVector2f(1.f, 0.f), Settings.Distance, Settings.Time);
		FVector2f Place = Origin;
		int32 Hits = 0;
		for (int32 Frame = 0; Frame < Fps; ++Frame)
		{
			const FVector2f Along = Dash.Step(1.f / Fps);
			const FVector2f Middle = Place + Along * 0.5f;
			Horde.HitInCircle(Middle, Settings.Radius + FMath::Sqrt(Along.SizeSquared()) * 0.5f, Settings.Damage, 0.f, EHordeEffect::Burning, Passed,
				[&](const FVector2f& Offset, float EnemyRadius) { return IsNearSegment(Offset + Along * 0.5f, Along, Settings.Radius + EnemyRadius); }, [&Hits](const FHordeSimHit&) { ++Hits; }, EHordeDamage::Trail);
			Place += Along;
		}
		TestFalse(TEXT("Rushet er over"), Dash.IsRunning());
		TestEqual(TEXT("Like langt ved alle bildefrekvenser"), Place.X, Settings.Distance, 0.5f);
		TestEqual(TEXT("Hver fiende treffes en gang"), Hits, 1);
		TestTrue(TEXT("Den hun passerte, brenner"), Horde.HasEffect(0, EHordeEffect::Burning));
		TestFalse(TEXT("Den langt unna brenner ikke"), Horde.HasEffect(1, EHordeEffect::Burning));
	}
	TestTrue(TEXT("Uten lengde er strekket et punkt"), IsNearSegment(FVector2f(30.f, 0.f), Origin, 40.f));
	TestFalse(TEXT("Bak starten teller ikke"), IsNearSegment(FVector2f(-60.f, 0.f), FVector2f(500.f, 0.f), 40.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBlazeFlashpointTest, "Hordespill.Brann.FlashpointSmellerDerDetBrenner", BlazeTest::Flags)
bool FBlazeFlashpointTest::RunTest(const FString&)
{
	using namespace BlazeTest;
	FFlashpointSim Flashpoint;
	TArray<FVector2f> None;
	TestFalse(TEXT("Ingenting uten ild"), Flashpoint.Begin(Origin, None));
	TestFalse(TEXT("Ikke i gang"), Flashpoint.IsRunning());

	TArray<FVector2f> Few = { FVector2f(900.f, 0.f), FVector2f(100.f, 0.f), FVector2f(110.f, 0.f) };
	TestTrue(TEXT("Starter"), Flashpoint.Begin(Origin, Few));
	const float SmallRadius = Flashpoint.GetRadius();
	const float SmallDamage = Flashpoint.GetDamage();
	TestEqual(TEXT("To tett sammen deler en"), Flashpoint.GetLeft(), 2);
	TArray<FVector2f> Places;
	for (int32 Frame = 0; Frame < 60; ++Frame) { Flashpoint.Step(1.f / 60.f, [&Places](const FVector2f& Place, TBitArray<>&) { Places.Add(Place); }); }
	TestEqual(TEXT("Alle smeller"), Places.Num(), 2);
	TestTrue(TEXT("Den naermeste foerst"), Places.Num() == 2 && Places[0].X < Places[1].X);

	TArray<FVector2f> Many;
	for (int32 Index = 0; Index < 400; ++Index) { Many.Add(FVector2f(100.f * (Index % 20), 100.f * (Index / 20))); }
	Flashpoint.Begin(Origin, Many);
	TestTrue(TEXT("Flere branner gir stoerre smell"), Flashpoint.GetRadius() > SmallRadius && Flashpoint.GetDamage() > SmallDamage);
	TestEqual(TEXT("Med et tak"), Flashpoint.GetLeft(), FFlashpointSettings::MaxBlasts);
	int32 Most = 0;
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		int32 Now = 0;
		Flashpoint.Step(1.f / 60.f, [&Now](const FVector2f&, TBitArray<>&) { ++Now; });
		Most = FMath::Max(Most, Now);
	}
	TestTrue(TEXT("Fordelt paa flere bilder"), Most <= FFlashpointSettings::MaxPerFrame);
	TestFalse(TEXT("Ferdig innen et sekund"), Flashpoint.IsRunning());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBlazeFlashpointCapTest, "Hordespill.Brann.FlashpointHarTakPerFiende", BlazeTest::Flags)
bool FBlazeFlashpointCapTest::RunTest(const FString&)
{
	using namespace BlazeTest;
	FHordeSim Horde(1);
	Horde.AddEnemy(FVector2f(50.f, 50.f), EHordeKind::Thornback);
	TArray<FVector2f> Fires;
	for (int32 Index = 0; Index < 64; ++Index) { Fires.Add(FVector2f(95.f * (Index % 8) - 330.f, 95.f * (Index / 8) - 330.f)); }
	FFlashpointSim Flashpoint;
	Flashpoint.Begin(Origin, Fires);
	int32 Hits = 0;
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		Flashpoint.Step(1.f / 60.f, [&](const FVector2f& Place, TBitArray<>& Struck)
		{
			Horde.HitInCircle(Place, Flashpoint.GetRadius(), 0.1f, 0.f, EHordeEffect::None, Struck, [&Hits](const FHordeSimHit&) { ++Hits; }, EHordeDamage::Burst);
		});
	}
	TestTrue(TEXT("Truffet flere ganger, men aldri flere enn taket"), Hits > 1 && Hits <= FFlashpointSettings::MaxHits);
	return true;
}

#endif
