#include "PetalSim.h"

#include "../HordeSim.h"
#include "../HordespillTypes.h"

namespace
{
	FVector2f OnCircle(float Angle) { return FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)); }

	/** Hvor mange slag som faller i dette bildet. Aldri flere enn at en pause i bildene ikke blir til en flom. */
	int32 CountStrikes(float& Since, float DeltaSeconds, float Interval)
	{
		Since += DeltaSeconds;
		const int32 Strikes = FMath::FloorToInt32(Since / Interval);
		Since -= Strikes * Interval;
		return FMath::Min(Strikes, 4);
	}
}

// --- Petal Ring ---

bool FPetalRingSim::TickTrigger(float DeltaSeconds, bool bHasTarget, float AttackSpeed)
{
	Cooldown -= FMath::Max(0.f, DeltaSeconds);
	if (Cooldown > 0.f) { return false; }
	if (!bHasTarget)
	{
		Cooldown = 0.f;
		return false;
	}
	// Tar med resten, saa takten er lik ved alle bildefrekvenser.
	Cooldown = FMath::Max(Cooldown + Settings.Interval / FMath::Max(AttackSpeed, 0.01f), 0.f);
	return true;
}

void FPetalRingSim::Launch(float Area, float Power)
{
	if (Waves.Num() >= MaxWaves) { Waves.RemoveAt(0, EAllowShrinking::No); }
	FWave& Wave = Waves.AddDefaulted_GetRef();
	Wave.Area = Area;
	Wave.Power = Power;
	// Annenhver starter mellom bladene i den forrige.
	Wave.Angle = (Count++ % 2) * UE_PI / Settings.Petals;
	Wave.Struck.Init(false, FHordeSim::MaxSlots);
}

void FPetalRingSim::Step(float DeltaSeconds, FStrike Strike)
{
	if (!(DeltaSeconds > 0.f)) { return; }
	for (FWave& Wave : Waves)
	{
		float Left = FMath::Min(DeltaSeconds, Settings.Time - Wave.Age);
		while (Left > 0.f)
		{
			const float Part = FMath::Min(Left, MaxStep);
			Left -= Part;
			Wave.Age += Part;
			Strike(Wave, GetRadius(Wave) + Settings.PetalRadius * Wave.Area);
		}
	}
	Waves.RemoveAll([this](const FWave& Wave) { return Wave.Age >= Settings.Time - UE_KINDA_SMALL_NUMBER; });
}

float FPetalRingSim::GetRadius(const FWave& Wave) const
{
	return Wave.Area * FMath::Lerp(Settings.StartRadius, Settings.EndRadius, FMath::Clamp(Wave.Age / Settings.Time, 0.f, 1.f));
}

FVector2f FPetalRingSim::GetPetal(const FWave& Wave, int32 Petal) const
{
	return OnCircle(Wave.Angle + UE_TWO_PI * Petal / Settings.Petals + Settings.Turn * Wave.Age / Settings.Time) * GetRadius(Wave);
}

bool FPetalRingSim::Hits(const FWave& Wave, const FVector2f& Offset, float EnemyRadius) const
{
	const float Reach = Settings.PetalRadius * Wave.Area + EnemyRadius;
	// De fleste staar ikke i naerheten av ringen.
	if (FMath::Abs(FMath::Sqrt(Offset.SizeSquared()) - GetRadius(Wave)) > Reach) { return false; }
	for (int32 Petal = 0; Petal < Settings.Petals; ++Petal)
	{
		if (FVector2f::DistSquared(Offset, GetPetal(Wave, Petal)) <= Reach * Reach) { return true; }
	}
	return false;
}

// --- Safe Garden ---

void FSafeGardenSim::Begin(const FVector2f& InCenter, float Area, FFlowerSim& Garden)
{
	Center = InCenter;
	Radius = Settings.Radius * Area;
	Age = 0.f;
	// Det foerste slaget kommer naar hagen er vokst fram.
	SinceStrike = Settings.Interval - Settings.GrowTime;
	constexpr float Limit = Hordespill::ArenaHalfSize - 60.f;
	for (int32 Index = 0; Index < Settings.Flowers; ++Index)
	{
		const FVector2f Place = Center + OnCircle(UE_TWO_PI * Index / Settings.Flowers) * Radius;
		Garden.Plant(FVector2f(FMath::Clamp(Place.X, -Limit, Limit), FMath::Clamp(Place.Y, -Limit, Limit)));
	}
}

float FSafeGardenSim::Step(float DeltaSeconds, const FVector2f& Player, TFunctionRef<void()> Strike)
{
	if (!IsActive() || !(DeltaSeconds > 0.f)) { return 0.f; }
	const float Used = FMath::Min(DeltaSeconds, Settings.Time - Age);
	Age += Used;
	for (int32 Left = CountStrikes(SinceStrike, Used, Settings.Interval); Left > 0; --Left) { Strike(); }
	if (Age >= Settings.Time) { Age = -1.f; }
	return FVector2f::DistSquared(Player, Center) <= Radius * Radius ? Settings.Heal * Used : 0.f;
}

bool FSafeGardenSim::IsAtEdge(const FVector2f& Offset, float EnemyRadius) const
{
	return FMath::Abs(FMath::Sqrt(Offset.SizeSquared()) - Radius) <= Settings.Edge * 0.5f + EnemyRadius;
}

float FSafeGardenSim::GetSize() const
{
	if (!IsActive()) { return 0.f; }
	return FMath::Min(1.f, Age / Settings.GrowTime) * FMath::Clamp((Settings.Time - Age) / 0.4f, 0.f, 1.f);
}

// --- Golden Hour ---

bool FGoldenHourSim::Begin(const FVector2f& Player, FFlowerSim& Garden)
{
	TArray<int32> Ids;
	TArray<FVector2f> Places;
	for (const FFlower& Flower : Garden.GetFlowers())
	{
		if (Flower.IsWilting()) { continue; }
		Ids.Add(Flower.Id);
		Places.Add(Flower.Position);
	}
	if (Ids.Num() == 0) { return false; }
	for (const int32 Id : Ids) { Garden.Pick(Id); }
	Joined = Places;
	Share = FMath::Min(1.f, static_cast<float>(Joined.Num()) / Settings.FullCount);
	Center = Player;
	Velocity = FVector2f(0.f, 0.f);
	Age = 0.f;
	SinceStrike = 0.f;
	return true;
}

void FGoldenHourSim::Step(float DeltaSeconds, const FVector2f* Target, TFunctionRef<void()> Strike)
{
	if (!IsActive() || !(DeltaSeconds > 0.f)) { return; }
	const float Used = FMath::Min(DeltaSeconds, Settings.Time - Age);
	Age += Used;
	if (Target)
	{
		const FVector2f Way = *Target - Center;
		const float Distance = FMath::Sqrt(Way.SizeSquared());
		// Svinger mykt, og fortsetter gjennom flokken i stedet for aa stoppe i den foerste.
		if (Distance > 1.f) { Velocity += (Way * (Settings.Speed / Distance) - Velocity) * (1.f - FMath::Exp(-4.f * Used)); }
	}
	Center += Velocity * Used;
	constexpr float Limit = Hordespill::ArenaHalfSize;
	Center = FVector2f(FMath::Clamp(Center.X, -Limit, Limit), FMath::Clamp(Center.Y, -Limit, Limit));
	for (int32 Left = CountStrikes(SinceStrike, Used, Settings.Interval); Left > 0; --Left) { Strike(); }
	if (Age >= Settings.Time) { Reset(); }
}

float FGoldenHourSim::GetSize() const
{
	if (!IsActive()) { return 0.f; }
	return FMath::Min(1.f, Age / 0.3f) * FMath::Clamp((Settings.Time - Age) / 0.4f, 0.f, 1.f);
}
