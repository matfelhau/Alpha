#include "../Fiender/PatternSim.h"
#include "../HordeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PatternTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr float NoBoss = 1.e9f;
	const FVector2f Places[] = { FVector2f(0.f, 0.f), FVector2f(2900.f, 0.f), FVector2f(-2900.f, 2900.f), FVector2f(1400.f, -2000.f) };

	float AngleTo(const FVector2f& From, const FVector2f& To) { return FMath::Atan2(To.Y - From.Y, To.X - From.X); }
	float Apart(float A, float B) { return FMath::Acos(FMath::Clamp(FMath::Cos(A - B), -1.f, 1.f)); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPatternRingTest, "Hordespill.Moenster.RingenHarEnAapningManRekker", PatternTest::Flags)
bool FPatternRingTest::RunTest(const FString& Parameters)
{
	using namespace PatternTest;
	constexpr float Dt = 1.f / 60.f;
	for (const FVector2f& Place : Places)
	{
		for (int32 Seed = 1; Seed <= 12; ++Seed)
		{
			// Venter 0, 1,5 eller 3 sekunder etter at ringen har kommet, og loeper saa rett ut.
			for (const float Wait : { 0.f, 1.5f, 3.f })
			{
				FHordeSim Sim(Seed);
				FPatternSim Pattern(Seed);
				Pattern.Force(EHordePattern::Ring, 1.f);
				Pattern.Reset(Seed);
				FVector2f Player = Place;
				float Came = -1.f;
				float Run = 0.f;
				bool bTouched = false;
				for (float Time = 0.f; Time < 12.f && Run < PatternTuning::Distance; Time += Dt)
				{
					Pattern.Step(Time, Player, false, NoBoss, Sim);
					const float Opening = Pattern.GetView().Opening;
					if (Came < 0.f && Sim.GetAliveCount() > 0)
					{
						Came = Time;
						TestTrue(TEXT("Kommer etter varselet"), Time >= 1.f + PatternTuning::WarnTime - 0.01f);
						// Aapningen peker inn i arenaen, og ingen staar i den.
						const FVector2f Exit = Player + FVector2f(FMath::Cos(Opening), FMath::Sin(Opening)) * PatternTuning::Distance;
						TestTrue(TEXT("Utgangen er inne i arenaen"), FMath::Abs(Exit.X) < Hordespill::ArenaHalfSize - 200.f && FMath::Abs(Exit.Y) < Hordespill::ArenaHalfSize - 200.f);
						for (int32 Index = 0; Index < Sim.Num(); ++Index)
						{
							TestTrue(TEXT("Aapningen er fri"), Apart(AngleTo(Player, Sim.GetPosition(Index)), Opening) >= PatternTuning::RingOpening * 0.5f - 0.01f);
							TestTrue(TEXT("Ikke tett paa spilleren"), (Sim.GetPosition(Index) - Player).Size() > PatternTuning::LeastDistance - 1.f);
						}
					}
					if (Came >= 0.f && Time >= Came + Wait)
					{
						Player += FVector2f(FMath::Cos(Opening), FMath::Sin(Opening)) * (Hordespill::PlayerSpeed * Dt);
						Run += Hordespill::PlayerSpeed * Dt;
					}
					Sim.Step(Dt, Player, true);
					bTouched |= Sim.FindTouching(Player) != INDEX_NONE;
				}
				TestTrue(TEXT("Ringen kom"), Came >= 0.f);
				TestFalse(FString::Printf(TEXT("Kommer seg ut uten aa bli truffet (%.0f, %.0f, venter %.1f)"), Place.X, Place.Y, Wait), bTouched);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPatternRingClosesTest, "Hordespill.Moenster.RingenErTettEllers", PatternTest::Flags)
bool FPatternRingClosesTest::RunTest(const FString& Parameters)
{
	using namespace PatternTest;
	FHordeSim Sim(3);
	FPatternSim Pattern(3);
	Pattern.Force(EHordePattern::Ring, 1.f);
	for (float Time = 0.f; Sim.GetAliveCount() == 0 && Time < 5.f; Time += 0.05f) { Pattern.Step(Time, Places[0], false, NoBoss, Sim); }
	TestEqual(TEXT("Alle fikk plass"), Sim.GetAliveCount(), PatternTuning::LeastCount);
	// Naermeste nabo er aldri lenger unna enn at ringen er tett naar den har naadd halvveis.
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		float Nearest = 1.e9f;
		for (int32 Other = 0; Other < Sim.Num(); ++Other) { if (Other != Index) { Nearest = FMath::Min(Nearest, (Sim.GetPosition(Index) - Sim.GetPosition(Other)).Size()); } }
		TestTrue(TEXT("Ingen andre hull"), Nearest < 230.f);
		TestTrue(TEXT("Staar ikke oppaa hverandre"), Nearest > 80.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPatternShapesTest, "Hordespill.Moenster.StroemOgKlynger", PatternTest::Flags)
bool FPatternShapesTest::RunTest(const FString& Parameters)
{
	using namespace PatternTest;
	for (const FVector2f& Place : Places)
	{
		for (int32 Seed = 1; Seed <= 10; ++Seed)
		{
			for (const EHordePattern Kind : { EHordePattern::Stream, EHordePattern::Clusters })
			{
				FHordeSim Sim(Seed);
				FPatternSim Pattern(Seed);
				Pattern.Force(Kind, 1.f);
				Pattern.Reset(Seed);
				// Horden staar stille her, saa vi ser hvor alle kom inn.
				for (float Time = 0.f; Time < 14.f; Time += 1.f / 30.f)
				{
					Pattern.Step(Time, Place, false, NoBoss, Sim);
				}
				const FPatternView& View = Pattern.GetView();
				TestTrue(TEXT("Alle kom"), Sim.GetAliveCount() >= PatternTuning::LeastCount - 6 && Sim.GetAliveCount() <= PatternTuning::MostCount);
				TestTrue(TEXT("Minst en retning"), View.NumAngles >= 1);
				for (int32 Index = 0; Index < Sim.Num(); ++Index)
				{
					float Off = UE_PI;
					for (int32 Angle = 0; Angle < View.NumAngles; ++Angle) { Off = FMath::Min(Off, Apart(AngleTo(Place, Sim.GetPosition(Index)), View.Angles[Angle])); }
					TestTrue(TEXT("Kommer derfra varselet peker"), Off < (Kind == EHordePattern::Stream ? 0.12f : 0.25f));
				}
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPatternOrderTest, "Hordespill.Moenster.SammeFroeGirSammeRunde", PatternTest::Flags)
bool FPatternOrderTest::RunTest(const FString& Parameters)
{
	using namespace PatternTest;
	auto Play = [](int32 Seed, int32 Fps, TArray<EHordePattern>& Order, TArray<float>& Starts, TArray<float>& Openings)
	{
		FHordeSim Sim(Seed);
		FPatternSim Pattern(Seed);
		EPatternPhase Last = EPatternPhase::Wait;
		for (int32 Index = 0; Index < 600 * Fps; ++Index)
		{
			const float Time = static_cast<float>(Index) / static_cast<float>(Fps);
			Pattern.Step(Time, Places[0], false, NoBoss, Sim);
			const FPatternView& View = Pattern.GetView();
			if (View.Phase == EPatternPhase::Warn && Last != EPatternPhase::Warn)
			{
				Order.Add(View.Kind);
				Starts.Add(Time);
				Openings.Add(View.Opening);
			}
			Last = View.Phase;
			Sim.SetPopulation(0, Places[0]);
			Sim.Step(0.0001f, Places[0], true);
		}
	};
	TArray<EHordePattern> OrderA, OrderB, OrderC;
	TArray<float> StartsA, StartsB, StartsC, OpeningsA, OpeningsB, OpeningsC;
	Play(7, 30, OrderA, StartsA, OpeningsA);
	Play(7, 144, OrderB, StartsB, OpeningsB);
	Play(8, 30, OrderC, StartsC, OpeningsC);
	TestTrue(FString::Printf(TEXT("Kommer jevnlig (%d)"), OrderA.Num()), OrderA.Num() >= 14 && OrderA.Num() <= 22);
	TestEqual(TEXT("Like mange ved ulik bildefrekvens"), OrderA.Num(), OrderB.Num());
	TestEqual(TEXT("Foerste til rett tid"), StartsA[0], PatternTuning::FirstTime, 0.05f);
	bool bDifferent = false;
	for (int32 Index = 0; Index < FMath::Min(OrderA.Num(), OrderB.Num()); ++Index)
	{
		TestTrue(TEXT("Samme rekkefoelge"), OrderA[Index] == OrderB[Index]);
		TestEqual(TEXT("Samme tid"), StartsA[Index], StartsB[Index], 1.f);
		TestEqual(TEXT("Samme aapning"), OpeningsA[Index], OpeningsB[Index], 0.001f);
		if (Index < OpeningsC.Num()) { bDifferent |= OrderA[Index] != OrderC[Index] || OpeningsA[Index] != OpeningsC[Index]; }
	}
	TestTrue(TEXT("Et annet froe gir en annen runde"), bDifferent);
	for (int32 Index = 0; Index + 2 < OrderA.Num(); Index += 3)
	{
		TestTrue(TEXT("Alle tre foer noen gjentas"), OrderA[Index] != OrderA[Index + 1] && OrderA[Index] != OrderA[Index + 2] && OrderA[Index + 1] != OrderA[Index + 2]);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPatternBossTest, "Hordespill.Moenster.AldriSammenMedBoss", PatternTest::Flags)
bool FPatternBossTest::RunTest(const FString& Parameters)
{
	using namespace PatternTest;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FHordeSim Sim(Seed);
		FPatternSim Pattern(Seed);
		int32 Before = 0;
		int32 After = 0;
		EPatternPhase Last = EPatternPhase::Wait;
		for (float Time = 0.f; Time < 400.f; Time += 0.05f)
		{
			const bool bBoss = Time >= 180.f && Time < 260.f;
			Pattern.Step(Time, Places[0], bBoss, Time < 180.f ? 180.f : 9999.f, Sim);
			const FPatternView& View = Pattern.GetView();
			if (bBoss || (Time > 180.f - PatternTuning::BeforeBoss && Time < 260.f + PatternTuning::AfterBoss - 0.1f)) { TestFalse(TEXT("Ingen moenstre rundt bossen"), View.IsShown()); }
			if (bBoss) { TestEqual(TEXT("Bossen styrer stroemmen selv"), Pattern.GetSpawnScale(), 1.f); }
			if (View.Phase == EPatternPhase::Warn && Last != EPatternPhase::Warn) { ++(Time < 180.f ? Before : After); }
			Last = View.Phase;
			Sim.SetPopulation(0, Places[0]);
		}
		TestTrue(TEXT("Moenstre foer og etter"), Before >= 2 && After >= 2);
	}
	// En boss som dukker opp midt i varselet, avbryter det.
	FHordeSim Sim(1);
	FPatternSim Pattern(1);
	Pattern.Force(EHordePattern::Ring, 1.f);
	Pattern.Step(1.f, Places[0], false, NoBoss, Sim);
	TestTrue(TEXT("Varsler"), Pattern.GetView().IsShown());
	Pattern.Step(2.f, Places[0], true, 0.f, Sim);
	TestFalse(TEXT("Avbrutt"), Pattern.GetView().IsShown());
	Pattern.Step(4.f, Places[0], false, NoBoss, Sim);
	TestEqual(TEXT("Ingen kom"), Sim.GetAliveCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPatternPaceTest, "Hordespill.Moenster.TempoOgTak", PatternTest::Flags)
bool FPatternPaceTest::RunTest(const FString& Parameters)
{
	using namespace PatternTest;
	// Alle doer med en gang. Totalen skal ligge naer den vanlige kurven, saa tempoet er som foer.
	auto Total = [](bool bPatterns, bool bKill)
	{
		FHordeSim Sim(5);
		FPatternSim Pattern(5);
		int32 Spawned = 0;
		int32 Most = 0;
		for (float Time = 0.f; Time < 600.f; Time += 0.05f)
		{
			if (bPatterns)
			{
				Pattern.Step(Time, Places[0], false, NoBoss, Sim);
				Sim.SetSpawnScale(Pattern.GetSpawnScale());
			}
			Sim.UpdateSpawning(Time, Places[0]);
			Spawned += Sim.GetAliveCount();
			Most = FMath::Max(Most, Sim.GetAliveCount());
			if (bKill) { Sim.SetPopulation(0, Places[0]); Sim.Step(0.0001f, Places[0], true); }
		}
		return bKill ? Spawned : Most;
	};
	const int32 Plain = Total(false, true);
	const int32 Mixed = Total(true, true);
	AddInfo(FString::Printf(TEXT("TEMPO 10 min: %d fiender uten moenstre, %d med"), Plain, Mixed));
	TestTrue(TEXT("Omtrent like mange fiender"), FMath::Abs(Mixed - Plain) < Plain / 10);
	// Pustepausen merkes ogsaa sent i runden, selv om moensteret ikke kan bli stoerre.
	for (const EHordePattern Kind : { EHordePattern::Ring, EHordePattern::Stream, EHordePattern::Clusters })
	{
		for (const float Start : { 60.f, 300.f, 540.f })
		{
			FHordeSim Sim(5);
			FPatternSim Pattern(5);
			Pattern.Force(Kind, Start);
			float Least = 1.f;
			for (float Time = Start; Time < Start + 16.f; Time += 0.05f) { Pattern.Step(Time, Places[0], false, NoBoss, Sim); Least = FMath::Min(Least, Pattern.GetSpawnScale()); }
			AddInfo(FString::Printf(TEXT("PAUSE moenster %d ved %.0f s: %d fiender, %.0f %% av stroemmen"), static_cast<int32>(Kind), Start, Sim.GetAliveCount(), Least * 100.f));
			TestTrue(TEXT("Hoeyst halve stroemmen i pausen"), Least <= 0.5f);
		}
	}
	const int32 Most = Total(true, false);
	TestTrue(FString::Printf(TEXT("Taket holder (%d)"), Most), Most >= 1500 && Most <= 1540);

	TestTrue(TEXT("Faa i starten"), FPatternSim::CountAt(PatternTuning::FirstTime) < 50);
	TestEqual(TEXT("Aldri flere enn dette"), FPatternSim::CountAt(3000.f), PatternTuning::MostCount);
	return true;
}

#endif
