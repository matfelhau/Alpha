#include "../FireballSim.h"
#include "../HordeSim.h"
#include "../PickupSim.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace HordePerf
{
	constexpr int32 Warmup = 120;
	constexpr int32 Frames = 360;
	constexpr float Delta = 1.f / 60.f;

	struct FSample
	{
		TArray<double> Times;

		FSample() { Times.Reserve(Frames); }

		void Record(int32 Frame, double Start, double End)
		{
			if (Frame >= 0) { Times.Add((End - Start) * 1000.0); }
		}

		FString Summary()
		{
			Times.Sort();
			double Total = 0.0;
			for (double Value : Times) { Total += Value; }
			return FString::Printf(TEXT("%.4f/%.4f"), Total / Times.Num(), Times[FMath::CeilToInt(Times.Num() * 0.95) - 1]);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordePerfTest, "Hordespill.Ytelse.Simulering",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FHordePerfTest::RunTest(const FString& Parameters)
{
	using namespace HordePerf;
	for (int32 Count : { 500, 1000, 2000 })
	{
		FHordeSim Horde(52);
		FFireballSim Balls;
		FPickupSim Pickups(52);
		FRandomStream Random(52);
		TArray<FPickup> Collected;
		Collected.Reserve(FPickupSim::MaxItems);
		FSample Movement, Queries, Projectiles, Experience, Total;
		int32 Hits = 0;
		int32 Gathered = 0;
		int32 Fired = 0;

		for (int32 Frame = -Warmup; Frame < Frames; ++Frame)
		{
			const float Angle = (Frame + Warmup) * Delta * 0.5f;
			const FVector2f Player(1100.f * FMath::Cos(Angle), 1100.f * FMath::Sin(Angle));
			const FVector Origin(Player.X, Player.Y, 65.f);

			// Fyll opp utenfor maalingen slik at hvert steg starter med samme belastning.
			Horde.SetPopulation(Count, Player);
			while (Pickups.GetItems().Num() < FPickupSim::MaxItems)
			{
				const float X = Random.FRandRange(-1600.f, 1600.f);
				const float Y = Random.FRandRange(-1600.f, 1600.f);
				Pickups.Drop(EPickupType::Exp, FVector2f(X, Y), 1);
			}
			const int32 Missing = FFireballSim::MaxBalls - Balls.GetActiveBallCount();
			for (int32 Index = 0; Index < Missing; ++Index)
			{
				const float Heading = Fired++ * 2.4f;
				Balls.Fire(Origin, FVector(FMath::Cos(Heading), FMath::Sin(Heading), 0.0), Origin);
			}
			if (Frame == 0)
			{
				TestEqual(TEXT("Antall fiender"), Horde.GetAliveCount(), Count);
				TestEqual(TEXT("Full kuleliste"), Balls.GetActiveBallCount(), FFireballSim::MaxBalls);
				TestEqual(TEXT("Full EXP-liste"), Pickups.GetItems().Num(), FPickupSim::MaxItems);
			}

			const double T0 = FPlatformTime::Seconds();
			Horde.Step(Delta, Player, true);
			const double T1 = FPlatformTime::Seconds();
			// Foerste soek bygger ogsaa opp rutenettet etter siste delsteg.
			const int32 Target = Horde.FindNearest(Player, Hordespill::FireballRange);
			const int32 Touch = Horde.FindTouching(Player);
			const double T2 = FPlatformTime::Seconds();
			const FFireballStepResult Result = Balls.Step(Delta, [&Horde](const FVector& A, const FVector& B)
			{
				const FHordeSimHit Hit = Horde.HitAlongSegment(FVector2f(A.X, A.Y), FVector2f(B.X, B.Y),
					Hordespill::FireballRadius, Hordespill::FireballDamage, 0.f);
				FFireballHit Out;
				Out.bHit = Hit.bHit;
				Out.bKilled = Hit.bKilled;
				Out.Location = FVector(Hit.EnemyPosition.X, Hit.EnemyPosition.Y, B.Z);
				return Out;
			});
			const double T3 = FPlatformTime::Seconds();
			Collected.Reset();
			Pickups.Step(Delta, Player, true, Collected);
			const double T4 = FPlatformTime::Seconds();

			if (Touch != INDEX_NONE && Target == INDEX_NONE) { AddError(TEXT("Kontakt uten maal innen rekkevidde")); return false; }
			Movement.Record(Frame, T0, T1);
			Queries.Record(Frame, T1, T2);
			Projectiles.Record(Frame, T2, T3);
			Experience.Record(Frame, T3, T4);
			Total.Record(Frame, T0, T4);
			if (Frame >= 0) { Hits += Result.Hits; Gathered += Collected.Num(); }
		}
		TestTrue(TEXT("Kuler traff og EXP ble samlet"), Hits > 0 && Gathered > 0);
		AddInfo(FString::Printf(TEXT("HordePerf enemies=%d frames=%d ms(mean/p95) horde=%s queries=%s balls=%s exp=%s total=%s hits=%d collected=%d"),
			Count, Frames, *Movement.Summary(), *Queries.Summary(), *Projectiles.Summary(), *Experience.Summary(), *Total.Summary(), Hits, Gathered));
	}
	return true;
}

#endif
