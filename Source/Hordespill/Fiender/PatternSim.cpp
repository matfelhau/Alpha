#include "PatternSim.h"

#include "../HordeSim.h"

namespace
{
	FVector2f PatternWay(float Angle) { return FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)); }

	bool PatternInside(const FVector2f& Point, float Margin)
	{
		const float Limit = Hordespill::ArenaHalfSize - Margin;
		return FMath::Abs(Point.X) <= Limit && FMath::Abs(Point.Y) <= Limit;
	}

	/** Mot midten er det alltid plass, ogsaa fra et hjoerne. */
	float PatternInward(const FVector2f& Player) { return Player.SizeSquared() > 1.f ? FMath::Atan2(-Player.Y, -Player.X) : 0.f; }

	/** Er det plass til en gruppe i denne retningen? */
	bool PatternFits(const FVector2f& Player, float Angle) { return PatternInside(Player + PatternWay(Angle) * PatternTuning::Distance, 250.f); }

	/** Vinkelen mellom to retninger, 0..pi. */
	float PatternApart(float A, float B) { return FMath::Acos(FMath::Clamp(FMath::Cos(A - B), -1.f, 1.f)); }
}

void FPatternSim::Reset(int32 Seed)
{
	Random.Initialize(Seed);
	View = FPatternView();
	PhaseEnd = FirstTime;
	CountLeft = 0;
	BagLeft = 0;
}

void FPatternSim::Force(EHordePattern Kind, float Seconds)
{
	Forced = Kind;
	FirstTime = Seconds;
	PhaseEnd = Seconds;
}

int32 FPatternSim::MissedAt(float RunTime) { return FHordeSim::SpawnedByTime(RunTime + PatternTuning::BreatherTime) - FHordeSim::SpawnedByTime(RunTime); }

int32 FPatternSim::CountAt(float RunTime)
{
	return FMath::Clamp(FMath::RoundToInt(static_cast<float>(MissedAt(RunTime)) * PatternTuning::CountScale), PatternTuning::LeastCount, PatternTuning::MostCount);
}

void FPatternSim::Step(float RunTime, const FVector2f& Player, bool bBoss, float BossTime, FHordeSim& Sim)
{
	using namespace PatternTuning;
	if (bBoss)
	{
		// Aldri sammen med en boss. Et varsel som er i gang, blir borte.
		View.Phase = EPatternPhase::Wait;
		CountLeft = 0;
		PhaseEnd = FMath::Max(PhaseEnd, RunTime + AfterBoss);
		return;
	}

	if (View.Phase == EPatternPhase::Wait)
	{
		constexpr float Longest = WarnTime + StreamRowTime * static_cast<float>(StreamMost / StreamWidth);
		if (RunTime < PhaseEnd || RunTime + Longest + BeforeBoss > BossTime) { return; }
		Start(Player);
		View.Phase = EPatternPhase::Warn;
		PhaseEnd = RunTime + WarnTime;
	}
	if (View.Phase == EPatternPhase::Warn)
	{
		View.Progress = FMath::Clamp(1.f - (PhaseEnd - RunTime) / WarnTime, 0.f, 1.f);
		// Spilleren kan ha loept mot en kant. Da flyttes retningen dit det er plass, mens varselet fortsatt vises.
		if (View.Kind == EHordePattern::Ring && !PatternFits(Player, View.Opening)) { View.Opening = PatternInward(Player); }
		if (View.Kind == EHordePattern::Stream && !PatternFits(Player, View.Angles[0])) { View.Angles[0] = PatternInward(Player); }
		if (RunTime < PhaseEnd) { return; }
		Release(RunTime, Player, Sim);
	}
	if (View.Phase == EPatternPhase::Release)
	{
		while (View.Kind == EHordePattern::Stream && CountLeft > 0 && RunTime >= NextRow)
		{
			ReleaseRow(Player, Sim);
			NextRow += StreamRowTime;
		}
		if (RunTime < PhaseEnd) { return; }
		View.Phase = EPatternPhase::Breather;
		BreatherScale = FMath::Clamp(1.f - static_cast<float>(Added) / static_cast<float>(FMath::Max(1, MissedAt(PhaseEnd))), 0.f, MostInBreather);
		PhaseEnd += BreatherTime;
	}
	if (View.Phase == EPatternPhase::Breather && RunTime >= PhaseEnd)
	{
		View.Phase = EPatternPhase::Wait;
		PhaseEnd += static_cast<float>(Random.FRandRange(LeastPause, MostPause));
	}
}

EHordePattern FPatternSim::PickKind()
{
	if (Forced != EHordePattern::Count) { return Forced; }
	constexpr int32 Num = static_cast<int32>(EHordePattern::Count);
	if (BagLeft == 0)
	{
		for (int32 Index = 0; Index < Num; ++Index) { Bag[Index] = static_cast<EHordePattern>(Index); }
		BagLeft = Num;
	}
	const int32 Pick = Random.RandRange(0, BagLeft - 1);
	const EHordePattern Kind = Bag[Pick];
	Bag[Pick] = Bag[--BagLeft];
	return Kind;
}

float FPatternSim::PickAngle(const FVector2f& Player)
{
	for (int32 Try = 0; Try < 16; ++Try)
	{
		const float Angle = Random.FRand() * UE_TWO_PI;
		if (PatternFits(Player, Angle)) { return Angle; }
	}
	return PatternInward(Player);
}

void FPatternSim::Start(const FVector2f& Player)
{
	View.Kind = PickKind();
	View.Progress = 0.f;
	View.NumAngles = 0;
	if (View.Kind == EHordePattern::Ring) { View.Opening = PickAngle(Player); }
	else if (View.Kind == EHordePattern::Stream) { View.Angles[View.NumAngles++] = PickAngle(Player); }
	else
	{
		for (int32 Try = 0; Try < 24 && View.NumAngles < PatternTuning::NumClusters; ++Try)
		{
			const float Angle = PickAngle(Player);
			bool bFree = true;
			for (int32 Index = 0; Index < View.NumAngles; ++Index) { bFree &= PatternApart(Angle, View.Angles[Index]) >= PatternTuning::ClusterApart; }
			if (bFree) { View.Angles[View.NumAngles++] = Angle; }
		}
	}
}

void FPatternSim::Release(float RunTime, const FVector2f& Player, FHordeSim& Sim)
{
	using namespace PatternTuning;
	View.Phase = EPatternPhase::Release;
	CountLeft = CountAt(RunTime);
	Added = 0;
	if (View.Kind == EHordePattern::Ring)
	{
		ReleaseRing(Player, Sim);
		PhaseEnd += RingShowTime;
	}
	else if (View.Kind == EHordePattern::Clusters) { ReleaseClusters(Player, Sim); }
	else
	{
		CountLeft = FMath::Min(CountLeft, StreamMost);
		Along = PatternWay(View.Angles[0]);
		Mouth = Player + Along * Distance;
		NextRow = PhaseEnd;
		PhaseEnd += StreamRowTime * static_cast<float>((CountLeft + StreamWidth - 1) / StreamWidth);
	}
}

bool FPatternSim::Add(const FVector2f& Point, const FVector2f& Player, FHordeSim& Sim)
{
	if (!Sim.HasRunRoom() || !PatternInside(Point, Hordespill::EnemyRadius) || (Point - Player).SizeSquared() < FMath::Square(PatternTuning::LeastDistance)) { return false; }
	if (!Sim.AddEnemy(Point)) { return false; }
	++Added;
	return true;
}

void FPatternSim::ReleaseRing(const FVector2f& Player, FHordeSim& Sim)
{
	using namespace PatternTuning;
	// Ved en kant er bare en del av ringen inne i arenaen. Alle fordeles paa den delen.
	constexpr int32 NumSpots = 180;
	constexpr float Arc = UE_TWO_PI - RingOpening;
	float Spots[NumSpots];
	int32 Valid = 0;
	for (int32 Index = 0; Index < NumSpots; ++Index)
	{
		const float Angle = View.Opening + RingOpening * 0.5f + Arc * (static_cast<float>(Index) + 0.5f) / NumSpots;
		if (PatternInside(Player + PatternWay(Angle) * Distance, Hordespill::EnemyRadius)) { Spots[Valid++] = Angle; }
	}
	const int32 Room = FMath::FloorToInt(Distance * Arc * static_cast<float>(Valid) / (NumSpots * RingSpacing));
	const int32 Count = FMath::Min(CountLeft, Room);
	for (int32 Index = 0; Index < Count; ++Index) { Add(Player + PatternWay(Spots[Index * Valid / Count]) * Distance, Player, Sim); }
	CountLeft = 0;
}

void FPatternSim::ReleaseRow(const FVector2f& Player, FHordeSim& Sim)
{
	using namespace PatternTuning;
	const FVector2f Aside(-Along.Y, Along.X);
	const int32 Count = FMath::Min(StreamWidth, CountLeft);
	for (int32 Index = 0; Index < Count; ++Index) { Add(Mouth + Aside * ((static_cast<float>(Index) - 0.5f * static_cast<float>(Count - 1)) * RingSpacing), Player, Sim); }
	CountLeft -= Count;
}

void FPatternSim::ReleaseClusters(const FVector2f& Player, FHordeSim& Sim)
{
	using namespace PatternTuning;
	// Spilleren kan ha flyttet seg. De som ikke har plass lenger, gir fiendene sine til resten.
	int32 Kept = 0;
	for (int32 Index = 0; Index < View.NumAngles; ++Index)
	{
		if (PatternFits(Player, View.Angles[Index])) { View.Angles[Kept++] = View.Angles[Index]; }
	}
	if (Kept == 0) { View.Angles[Kept++] = PatternInward(Player); }
	View.NumAngles = Kept;
	for (int32 Index = 0; Index < CountLeft; ++Index)
	{
		// Solsikkemoenster, som gruppene i FHordeSim.
		const float Number = static_cast<float>(Index / Kept);
		const FVector2f Center = Player + PatternWay(View.Angles[Index % Kept]) * Distance;
		Add(Center + PatternWay(Number * 2.4f) * (Hordespill::EnemyRadius * 1.3f * FMath::Sqrt(Number)), Player, Sim);
	}
	CountLeft = 0;
}
