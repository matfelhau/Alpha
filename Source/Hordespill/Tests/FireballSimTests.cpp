#include "../FireballSim.h"
#include "../HordespillTypes.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace FireballTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FFireballHit Miss(const FVector&, const FVector&) { return FFireballHit(); }

	int32 CountShots(float Fps, float Seconds)
	{
		FFireballSim Sim;
		int32 Shots = 0;
		const int32 Frames = FMath::RoundToInt(Fps * Seconds);
		for (int32 Frame = 0; Frame < Frames; ++Frame) { Shots += Sim.TickTrigger(1.f / Fps, true) ? 1 : 0; }
		return Shots;
	}

	/** Skyter mot et maal i jevn bevegelse. true hvis kula kommer naer nok. */
	bool HitsMovingTarget(const FVector& Start, const FVector& Velocity, float Fps, bool bLead)
	{
		FFireballSim Sim;
		const FFireballSettings& Settings = Sim.GetSettings();
		FVector Target = Start;
		const FVector Aim = bLead ? FFireballSim::PredictAimPoint(FVector::ZeroVector, Start, Velocity, Settings.Speed, Settings.MaxLeadTime) : Start;
		Sim.Fire(FVector::ZeroVector, Aim, FVector::ZeroVector);

		bool bHit = false;
		for (int32 Frame = 0; Frame < 1000 && Sim.GetActiveBallCount() > 0; ++Frame)
		{
			Target += Velocity / Fps;
			Sim.Step(1.f / Fps, [&Target, &bHit](const FVector& A, const FVector& B)
			{
				FFireballHit Hit;
				const FVector Flat(Target.X, Target.Y, 0.0);
				const FVector Closest = FMath::ClosestPointOnSegment(Flat, FVector(A.X, A.Y, 0.0), FVector(B.X, B.Y, 0.0));
				// Trangere enn i spillet, saa testen maaler siktet.
				Hit.bHit = FVector::Dist(Closest, Flat) < 25.0;
				Hit.Location = Target;
				bHit |= Hit.bHit;
				return Hit;
			});
		}
		return bHit;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballNoTargetTest, "Hordespill.Ildkule.SkyterIkkeUtenMaal", FireballTest::Flags)
bool FFireballNoTargetTest::RunTest(const FString& Parameters)
{
	FFireballSim Sim;
	int32 Shots = 0;
	for (int32 Frame = 0; Frame < 600; ++Frame) { Shots += Sim.TickTrigger(1.f / 60.f, false) ? 1 : 0; }
	TestEqual(TEXT("Ingen skudd uten maal"), Shots, 0);
	TestTrue(TEXT("Foerste skudd kommer straks"), Sim.TickTrigger(1.f / 60.f, true));
	TestFalse(TEXT("Ingen oppsparte skudd"), Sim.TickTrigger(1.f / 60.f, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballRateTest, "Hordespill.Ildkule.LikSkuddtakt", FireballTest::Flags)
bool FFireballRateTest::RunTest(const FString& Parameters)
{
	const int32 Slow = FireballTest::CountShots(30.f, 20.f);
	const int32 Fast = FireballTest::CountShots(240.f, 20.f);
	TestTrue(FString::Printf(TEXT("Samme takt ved 30 (%d) og 240 (%d) FPS"), Slow, Fast), FMath::Abs(Slow - Fast) <= 1);
	TestTrue(TEXT("Omtrent tre skudd i sekundet"), FMath::Abs(Slow - 60) <= 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballLeadTest, "Hordespill.Ildkule.Forhaandssikting", FireballTest::Flags)
bool FFireballLeadTest::RunTest(const FString& Parameters)
{
	const FVector Sideways(0.0, 270.0, 0.0);
	const FVector Diagonal(-190.0, -190.0, 0.0);
	for (const float Fps : { 30.f, 240.f })
	{
		TestTrue(TEXT("Treffer maal paa tvers"), FireballTest::HitsMovingTarget(FVector(800.0, 0.0, 0.0), Sideways, Fps, true));
		TestTrue(TEXT("Treffer maal paa skraa"), FireballTest::HitsMovingTarget(FVector(500.0, 600.0, 0.0), Diagonal, Fps, true));
		TestFalse(TEXT("Bommer uten forhaandssikting"), FireballTest::HitsMovingTarget(FVector(800.0, 0.0, 0.0), Sideways, Fps, false));
	}
	const FVector Limited = FFireballSim::PredictAimPoint(FVector::ZeroVector, FVector(5000.0, 0.0, 0.0), Sideways, 1700.f, 0.5f);
	TestTrue(TEXT("Ledetiden er begrenset"), FMath::IsNearlyEqual(Limited.Y, 135.0, 0.1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballRangeTest, "Hordespill.Ildkule.DoerVedRekkevidde", FireballTest::Flags)
bool FFireballRangeTest::RunTest(const FString& Parameters)
{
	FFireballSim Sim;
	const float Range = Sim.GetSettings().Range;
	Sim.Fire(FVector::ZeroVector, FVector::ForwardVector, FVector::ZeroVector);
	double Farthest = 0.0;
	for (int32 Frame = 0; Frame < 600; ++Frame)
	{
		Sim.Step(1.f / 60.f, [&Farthest](const FVector&, const FVector& End)
		{
			Farthest = FMath::Max(Farthest, End.X);
			return FFireballHit();
		});
	}
	TestEqual(TEXT("Kula er borte"), Sim.GetActiveBallCount(), 0);
	TestTrue(TEXT("Den fikk fly hele rekkevidden, ikke lenger"), FMath::IsNearlyEqual(Farthest, double(Range), 1.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballSingleHitTest, "Hordespill.Ildkule.EttTreffPerKule", FireballTest::Flags)
bool FFireballSingleHitTest::RunTest(const FString& Parameters)
{
	FFireballSim Sim;
	Sim.Fire(FVector::ZeroVector, FVector::ForwardVector, FVector::ZeroVector);
	int32 Calls = 0;
	int32 Hits = 0;
	int32 Kills = 0;
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		const FFireballStepResult Result = Sim.Step(1.f / 60.f, [&Calls](const FVector&, const FVector& End)
		{
			++Calls;
			FFireballHit Hit;
			Hit.bHit = true;
			Hit.bKilled = true;
			Hit.Location = End;
			return Hit;
		});
		Hits += Result.Hits;
		Kills += Result.Kills;
	}
	TestEqual(TEXT("Ett kollisjonskall"), Calls, 1);
	TestEqual(TEXT("Ett treff"), Hits, 1);
	TestEqual(TEXT("Ett drap"), Kills, 1);
	TestEqual(TEXT("Kula er borte"), Sim.GetActiveBallCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballResetTest, "Hordespill.Ildkule.Nullstilling", FireballTest::Flags)
bool FFireballResetTest::RunTest(const FString& Parameters)
{
	FFireballSim Sim;
	Sim.TickTrigger(0.01f, true);
	Sim.Fire(FVector::ZeroVector, FVector::ForwardVector, FVector::ZeroVector);
	Sim.Step(0.01f, [](const FVector&, const FVector& End)
	{
		FFireballHit Hit;
		Hit.bHit = true;
		Hit.Location = End;
		return Hit;
	});
	Sim.Fire(FVector::ZeroVector, FVector::ForwardVector, FVector::ZeroVector);
	TestTrue(TEXT("Treffet lagde gnister"), Sim.GetSparks().ContainsByPredicate([](const FFireSpark& Spark) { return Spark.IsAlive(); }));

	Sim.Reset();
	TestEqual(TEXT("Ingen kuler"), Sim.GetActiveBallCount(), 0);
	TestFalse(TEXT("Ingen gnister"), Sim.GetSparks().ContainsByPredicate([](const FFireSpark& Spark) { return Spark.IsAlive(); }));
	TestFalse(TEXT("Ingen poff"), Sim.GetPuffs().ContainsByPredicate([](const FFirePuff& Puff) { return Puff.IsAlive(); }));
	TestTrue(TEXT("Klar til aa skyte straks"), Sim.TickTrigger(0.01f, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballLargeStepTest, "Hordespill.Ildkule.StoreTidssteg", FireballTest::Flags)
bool FFireballLargeStepTest::RunTest(const FString& Parameters)
{
	// Strekkene skal henge sammen fra start til rekkevidden, ogsaa med store og ujevne ruter.
	FFireballSim Sim;
	Sim.Fire(FVector(40.0, 0.0, 65.0), FVector::ForwardVector, FVector(0.0, 0.0, 65.0));
	FVector Expected(0.0, 0.0, 65.0);
	bool bConnected = true;
	for (const float Delta : { 0.016f, 0.4f, 0.1f, 2.f })
	{
		Sim.Step(Delta, [&Expected, &bConnected](const FVector& Start, const FVector& End)
		{
			bConnected &= Start.Equals(Expected, 0.01);
			Expected = End;
			return FFireballHit();
		});
	}
	TestTrue(TEXT("Ingen hull mellom strekkene"), bConnected);
	TestTrue(TEXT("Siste strekk stopper ved rekkevidden"), FMath::IsNearlyEqual(Expected.X, 40.0 + Sim.GetSettings().Range, 0.5));

	// Et tynt maal midt i ett enormt steg.
	Sim.Reset();
	Sim.Fire(FVector::ZeroVector, FVector::ForwardVector, FVector::ZeroVector);
	const FFireballStepResult Result = Sim.Step(5.f, [](const FVector& Start, const FVector& End)
	{
		FFireballHit Hit;
		Hit.bHit = Start.X <= 700.0 && End.X >= 700.0;
		Hit.Location = FVector(700.0, 0.0, 0.0);
		return Hit;
	});
	TestEqual(TEXT("Maalet ble truffet"), Result.Hits, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballFadeTest, "Hordespill.Ildkule.DoerUtEtterRunden", FireballTest::Flags)
bool FFireballFadeTest::RunTest(const FString& Parameters)
{
	FFireballSim Sim;
	Sim.Fire(FVector::ZeroVector, FVector::ForwardVector, FVector::ZeroVector);
	Sim.FadeOutBalls();
	int32 Calls = 0;
	for (int32 Frame = 0; Frame < 30; ++Frame)
	{
		Sim.Step(1.f / 60.f, [&Calls](const FVector& Start, const FVector& End)
		{
			++Calls;
			return FireballTest::Miss(Start, End);
		});
	}
	TestEqual(TEXT("Ingen treffsjekk"), Calls, 0);
	TestEqual(TEXT("Kula er borte"), Sim.GetActiveBallCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballSteerTest, "Hordespill.Ildkule.SvingerMotMagnetiserte", FireballTest::Flags)
bool FFireballSteerTest::RunTest(const FString& Parameters)
{
	const FVector Target(700.0, 260.0, 0.0);
	auto Closest = [&Target](bool bPull, float Fps)
	{
		FFireballSim Sim;
		Sim.Fire(FVector::ZeroVector, FVector::ForwardVector, FVector::ZeroVector);
		double Best = 1e6;
		for (int32 Frame = 0; Frame < 1000 && Sim.GetActiveBallCount() > 0; ++Frame)
		{
			Sim.Steer(1.f / Fps, 5.f, [&Target, bPull](const FVector&, FVector& Out) { Out = Target; return bPull; });
			Sim.Step(1.f / Fps, [&Target, &Best](const FVector& A, const FVector& B)
			{
				const FVector Near = FMath::ClosestPointOnSegment(Target, FVector(A.X, A.Y, 0.0), FVector(B.X, B.Y, 0.0));
				Best = FMath::Min(Best, FVector::Dist(Near, Target));
				return FFireballHit();
			});
		}
		return Best;
	};
	TestTrue(TEXT("Uten magnet gaar den rett forbi"), Closest(false, 60.f) > 200.0);
	for (const float Fps : { 30.f, 60.f, 144.f }) { TestTrue(TEXT("Med magnet treffer den"), Closest(true, Fps) < Hordespill::EnemyRadius); }
	return true;
}

#endif
