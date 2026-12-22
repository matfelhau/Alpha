#include "FireballSim.h"

namespace FireballSimTuning
{
	constexpr int32 Seed = 7331;
	constexpr float FadeTime = 0.25f;
	/** Hvor fort kula finner flygehoeyden, per sekund. */
	constexpr float HeightRate = 7.f;
	/** Effekten legges litt foran fienden, ellers skjules den inni kroppen. */
	constexpr float ImpactPullback = 30.f;

	constexpr float SparkGravity = 1500.f;
	constexpr float SparkDrag = 3.2f;
	constexpr float SparkFloor = 5.f;
	constexpr float SparkSpread = 0.65f; // radianer til hver side
}

FFireballSim::FFireballSim(const FFireballSettings& InSettings)
	: Settings(InSettings)
	, Random(FireballSimTuning::Seed)
{
	Balls.SetNum(MaxBalls);
	Sparks.SetNum(MaxSparks);
	Puffs.SetNum(MaxPuffs);
}

void FFireballSim::Reset()
{
	for (FFireball& Ball : Balls) { Ball = FFireball(); }
	for (FFireSpark& Spark : Sparks) { Spark = FFireSpark(); }
	for (FFirePuff& Puff : Puffs) { Puff = FFirePuff(); }
	NextSpark = 0;
	NextPuff = 0;
	Cooldown = 0.f;
	Random.Initialize(FireballSimTuning::Seed);
}

bool FFireballSim::TickTrigger(float DeltaSeconds, bool bHasTarget)
{
	// Naar skuddet allerede var klart, skal ventetid uten maal ikke korte ned neste intervall.
	if (Cooldown > 0.f) { Cooldown -= FMath::Max(0.f, DeltaSeconds); }
	if (!bHasTarget)
	{
		// Klar, men ingen oppsparte skudd.
		Cooldown = FMath::Max(0.f, Cooldown);
		return false;
	}
	if (Cooldown > 0.f) { return false; }

	// Resten tas med videre, saa takten blir lik ved alle bildefrekvenser.
	Cooldown = FMath::Max(0.f, Cooldown + Settings.Interval);
	return true;
}

FVector FFireballSim::PredictAimPoint(const FVector& Origin, const FVector& Target, const FVector& TargetVelocity, float Speed, float MaxLeadTime)
{
	const FVector2D To(Target.X - Origin.X, Target.Y - Origin.Y);
	const FVector2D Velocity(TargetVelocity.X, TargetVelocity.Y);
	const double Distance = To.Size();
	if (Speed <= UE_KINDA_SMALL_NUMBER || Distance <= UE_KINDA_SMALL_NUMBER) { return Target; }

	// |To + Velocity * t| = Speed * t
	const double A = Velocity.SizeSquared() - double(Speed) * double(Speed);
	const double B = 2.0 * FVector2D::DotProduct(To, Velocity);
	const double C = To.SizeSquared();
	double Time = Distance / Speed;
	if (A < -1.0)
	{
		// Maalet er tregere enn kula: noeyaktig en positiv loesning.
		Time = (-B - FMath::Sqrt(B * B - 4.0 * A * C)) / (2.0 * A);
	}
	Time = FMath::Clamp(Time, 0.0, double(MaxLeadTime));
	return FVector(Target.X + Velocity.X * Time, Target.Y + Velocity.Y * Time, Target.Z);
}

bool FFireballSim::Fire(const FVector& Origin, const FVector& Direction, const FVector& SweepFrom)
{
	const FVector FlatDirection = Direction.GetSafeNormal2D();
	if (FlatDirection.IsNearlyZero()) { return false; }

	for (FFireball& Ball : Balls)
	{
		if (Ball.bActive) { continue; }
		Ball = FFireball();
		Ball.bActive = true;
		Ball.Position = Origin;
		Ball.SweepStart = FVector(SweepFrom.X, SweepFrom.Y, Origin.Z);
		Ball.Direction = FlatDirection;
		Ball.Phase = RandomRange(0.f, UE_TWO_PI);
		return true;
	}
	return false;
}

void FFireballSim::Steer(float DeltaSeconds, float Turn, FFindPull FindPull)
{
	const float Most = Turn * FMath::Max(0.f, DeltaSeconds);
	for (FFireball& Ball : Balls)
	{
		FVector Target;
		if (!Ball.bActive || Ball.bFading || !FindPull(Ball.Position, Target)) { continue; }
		const FVector2D Wanted(Target.X - Ball.Position.X, Target.Y - Ball.Position.Y);
		const FVector2D Now(Ball.Direction.X, Ball.Direction.Y);
		// Vinkelen mellom dem, med fortegn. 0 naar kula er rett over maalet.
		const double Angle = FMath::Atan2(Now.X * Wanted.Y - Now.Y * Wanted.X, Now.X * Wanted.X + Now.Y * Wanted.Y);
		const double Step = FMath::Clamp(Angle, -static_cast<double>(Most), static_cast<double>(Most));
		const double Cos = FMath::Cos(Step);
		const double Sin = FMath::Sin(Step);
		Ball.Direction = FVector(Now.X * Cos - Now.Y * Sin, Now.X * Sin + Now.Y * Cos, 0.0);
	}
}

FFireballStepResult FFireballSim::Step(float DeltaSeconds, FCollide Collide)
{
	using namespace FireballSimTuning;

	FFireballStepResult Result;
	if (DeltaSeconds <= 0.f) { return Result; }

	// Foerst, saa nye effekter vises en hel rute foer de eldes.
	StepEffects(DeltaSeconds);

	const float HeightAlpha = 1.f - FMath::Exp(-HeightRate * DeltaSeconds);
	for (FFireball& Ball : Balls)
	{
		if (!Ball.bActive) { continue; }
		Ball.Age += DeltaSeconds;

		const float Move = FMath::Min(Settings.Speed * DeltaSeconds, FMath::Max(0.f, Settings.Range - Ball.Travelled));
		FVector End = Ball.Position + Ball.Direction * Move;
		End.Z += (Settings.FlightHeight - End.Z) * HeightAlpha;

		if (Ball.bFading)
		{
			Ball.Fade -= DeltaSeconds / FadeTime;
			if (Ball.Fade <= 0.f)
			{
				Ball.bActive = false;
				continue;
			}
		}
		else
		{
			const FFireballHit Hit = Collide(Ball.SweepStart, End);
			if (Hit.bHit)
			{
				Ball.bActive = false;
				const FVector Target(Hit.Location.X, Hit.Location.Y, End.Z);
				FVector Impact = FMath::ClosestPointOnSegment(Target, Ball.SweepStart, End) - Ball.Direction * ImpactPullback;
				Impact.Z = End.Z;
				SpawnImpact(Impact, Ball.Direction, Hit.bKilled);
				++Result.Hits;
				Result.Kills += Hit.bKilled ? 1 : 0;
				Result.LastHitLocation = Impact;
				continue;
			}
		}

		Ball.Position = End;
		Ball.SweepStart = End;
		Ball.Travelled += Move;
		if (Ball.Travelled >= Settings.Range - 0.1f)
		{
			Ball.bActive = false;
			SpawnSparks(Ball.Position, Ball.Direction, 4, 260.f, 9.f);
		}
	}
	return Result;
}

void FFireballSim::FadeOutBalls()
{
	for (FFireball& Ball : Balls) { Ball.bFading = true; }
}

int32 FFireballSim::GetActiveBallCount() const
{
	int32 Count = 0;
	for (const FFireball& Ball : Balls) { Count += Ball.bActive ? 1 : 0; }
	return Count;
}

void FFireballSim::StepEffects(float DeltaSeconds)
{
	using namespace FireballSimTuning;

	const float Drag = FMath::Exp(-SparkDrag * DeltaSeconds);
	for (FFireSpark& Spark : Sparks)
	{
		if (!Spark.IsAlive()) { continue; }
		Spark.Age += DeltaSeconds;
		Spark.Velocity *= Drag;
		Spark.Velocity.Z -= SparkGravity * DeltaSeconds;
		Spark.Position += Spark.Velocity * DeltaSeconds;
		if (Spark.Position.Z < SparkFloor && Spark.Velocity.Z < 0.f)
		{
			Spark.Position.Z = SparkFloor;
			Spark.Velocity.Z *= -0.35f;
		}
	}
	for (FFirePuff& Puff : Puffs)
	{
		if (Puff.IsAlive()) { Puff.Age += DeltaSeconds; }
	}
}

void FFireballSim::SpawnImpact(const FVector& Location, const FVector& Direction, bool bKilled)
{
	FFirePuff& Puff = Puffs[NextPuff];
	NextPuff = (NextPuff + 1) % MaxPuffs;
	Puff.Position = Location;
	Puff.Age = 0.f;
	Puff.Life = bKilled ? 0.34f : 0.2f;
	Puff.Size = bKilled ? 62.f : 34.f;
	Puff.Phase = RandomRange(0.f, UE_TWO_PI);

	SpawnSparks(Location, Direction, bKilled ? 22 : 9, bKilled ? 1000.f : 760.f, bKilled ? 15.f : 11.f);
}

void FFireballSim::SpawnSparks(const FVector& Location, const FVector& Direction, int32 Count, float Speed, float Size)
{
	const float BaseAngle = FMath::Atan2(static_cast<float>(Direction.Y), static_cast<float>(Direction.X));
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// Full pool: den eldste gnisten gjenbrukes.
		FFireSpark& Spark = Sparks[NextSpark];
		NextSpark = (NextSpark + 1) % MaxSparks;

		const float Angle = BaseAngle + RandomRange(-FireballSimTuning::SparkSpread, FireballSimTuning::SparkSpread);
		const float Flat = Speed * RandomRange(0.35f, 1.f);
		Spark.Position = Location;
		Spark.Velocity = FVector(FMath::Cos(Angle) * Flat, FMath::Sin(Angle) * Flat, Speed * RandomRange(0.1f, 0.6f));
		Spark.Age = 0.f;
		Spark.Life = RandomRange(0.22f, 0.5f);
		Spark.Size = Size * RandomRange(0.6f, 1.2f);
	}
}
