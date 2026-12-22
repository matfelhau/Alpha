#include "../BeatClock.h"
#include "../ChordSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ChordTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Center(0.f, 0.f);
	bool Everyone(const FVector2f&, float) { return true; }

	/** Slag og totalt tidspunkt for hvert av dem, over ti sekunder med bildene Next gir. */
	TArray<double> BeatTimes(TFunctionRef<float(int32)> Next)
	{
		FBeatClock Clock(120.f);
		TArray<double> Times;
		double Time = 0.0;
		for (int32 Frame = 0; Time < 10.2; ++Frame)
		{
			const float Delta = Next(Frame);
			Time += Delta;
			Clock.Advance(Delta);
			for (int32 Back = Clock.GetPassed() - 1; Back >= 0; --Back) { Times.Add(Time - Clock.GetAge(Back)); }
		}
		return Times;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeatSteadyTest, "Hordespill.Lyric.TaktenHolderVedUjevneBilder", ChordTest::Flags)
bool FBeatSteadyTest::RunTest(const FString&)
{
	FRandomStream Random(5);
	TArray<TArray<double>> Runs;
	Runs.Add(ChordTest::BeatTimes([](int32) { return 1.f / 30.f; }));
	Runs.Add(ChordTest::BeatTimes([](int32) { return 1.f / 300.f; }));
	// Ujevnt, med hakk paa 1,3 sekunder: flere slag i samme bilde.
	Runs.Add(ChordTest::BeatTimes([&Random](int32 Frame) { return Frame % 40 == 39 ? 1.3f : Random.FRandRange(0.002f, 0.06f); }));
	for (const TArray<double>& Times : Runs)
	{
		if (!TestTrue(TEXT("Ingen slag er mistet"), Times.Num() >= 20)) { return false; }
		for (int32 Index = 0; Index < 20; ++Index) { TestTrue(TEXT("Slaget faller hvert halve sekund"), FMath::Abs(Times[Index] - 0.5 * (Index + 1)) < 0.001); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeatPauseTest, "Hordespill.Lyric.TaktenStaarStilleIPause", ChordTest::Flags)
bool FBeatPauseTest::RunTest(const FString&)
{
	FBeatClock Clock(120.f);
	Clock.Advance(0.3f);
	const float Before = Clock.GetTimeToNext();
	for (int32 Frame = 0; Frame < 100; ++Frame) { Clock.Advance(0.f); }
	TestEqual(TEXT("Samme sted i takten"), Clock.GetTimeToNext(), Before);
	Clock.Advance(0.25f);
	TestEqual(TEXT("Slaget kommer etter pausen"), Clock.GetPassed(), 1);
	Clock.Advance(0.f);
	TestEqual(TEXT("Samme slag telles ikke igjen"), Clock.GetPassed(), 0);
	Clock.Reset();
	TestEqual(TEXT("Ny runde starter paa nytt"), Clock.GetTimeToNext(), 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChordOnceTest, "Hordespill.Lyric.RingenTrefferHverFiendeEnGang", ChordTest::Flags)
bool FChordOnceTest::RunTest(const FString&)
{
	for (const float Fps : { 5.f, 30.f, 300.f })
	{
		FHordeSim Horde(3);
		// Innenfor, akkurat innenfor og godt utenfor rekkevidden.
		const float MaxRadius = FChordSettings().MaxRadius;
		Horde.AddEnemy(FVector2f(100.f, 0.f));
		Horde.AddEnemy(FVector2f(0.f, -250.f));
		Horde.AddEnemy(FVector2f(-MaxRadius, 0.f));
		Horde.AddEnemy(FVector2f(0.f, MaxRadius + 200.f));
		FChordSim Chord;
		Chord.Play(ChordTest::Center, 1, 0.f);
		int32 Hits = 0;
		for (int32 Frame = 0; Frame < Fps * 2.f; ++Frame)
		{
			Chord.Step(1.f / Fps, [&](FChordRing& Ring, float Radius)
			{
				Horde.HitInCircle(Ring.Center, Radius, 1.f, 0.f, Ring.Struck, ChordTest::Everyone, [&Hits](const FHordeSimHit&) { ++Hits; });
			});
		}
		TestEqual(FString::Printf(TEXT("Tre treff ved %.0f FPS"), Fps), Hits, 3);
		TestEqual(TEXT("Ringen forsvinner"), Chord.GetRings().Num(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChordKillTest, "Hordespill.Lyric.RingenDreperOgDytterUtover", ChordTest::Flags)
bool FChordKillTest::RunTest(const FString&)
{
	FHordeSim Horde(3);
	Horde.AddEnemy(FVector2f(200.f, 0.f));
	TBitArray<> Struck(false, FHordeSim::MaxSlots);
	int32 Kills = 0;
	auto Count = [&Kills](const FHordeSimHit& Hit) { Kills += Hit.bKilled ? 1 : 0; };
	Horde.HitInCircle(ChordTest::Center, 400.f, 1.f, 600.f, Struck, ChordTest::Everyone, Count);
	const float Before = Horde.GetPosition(0).X;
	Horde.Step(0.05f, ChordTest::Center, true);
	TestTrue(TEXT("Dyttet bort fra midten"), Horde.GetPosition(0).X > Before);
	Horde.HitInCircle(ChordTest::Center, 400.f, 1000.f, 0.f, Struck, ChordTest::Everyone, Count);
	TestEqual(TEXT("Merket fiende treffes ikke igjen"), Kills, 0);
	Struck.Init(false, FHordeSim::MaxSlots);
	Horde.HitInCircle(ChordTest::Center, 400.f, 1000.f, 0.f, Struck, ChordTest::Everyone, Count);
	Struck.Init(false, FHordeSim::MaxSlots);
	Horde.HitInCircle(ChordTest::Center, 400.f, 1000.f, 0.f, Struck, ChordTest::Everyone, Count);
	TestEqual(TEXT("Dreper en gang"), Kills, 1);
	TestEqual(TEXT("Ett drap telles"), Horde.GetKillCount(), 1);
	return true;
}

#endif
