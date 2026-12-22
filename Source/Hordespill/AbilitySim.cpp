#include "AbilitySim.h"

namespace
{
	FVector2f LimitLength(const FVector2f& Way, float Longest)
	{
		const float Length = Way.Size();
		return Length > Longest ? Way * (Longest / Length) : Way;
	}
}

void FTrailSim::Reset()
{
	Points.Reset();
	Embers.Reset();
	LayLeft = 0.f;
	SincePoint = 0.f;
}

void FTrailSim::Begin(const FVector2f& Position)
{
	End();
	Head = Position;
	SincePoint = 0.f;
	LayLeft = Settings.LayTime;
	AddPoint(Position, 0.f, false);
}

void FTrailSim::End()
{
	if (LayLeft <= 0.f) { return; }
	LayLeft = 0.f;
	AddPoint(Head, 0.f, true);
}

void FTrailSim::Follow(float DeltaSeconds, TFunctionRef<bool(const FVector2f& From, FVector2f& OutEnemy)> Find)
{
	if (Settings.FollowSpeed <= 0.f || !(DeltaSeconds > 0.f)) { return; }
	// Det nyeste punktet henger fast i spilleren mens sporet legges.
	const int32 Count = IsLaying() ? Points.Num() - 1 : Points.Num();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FTrailPoint& Point = Points[Index];
		Point.LookLeft -= DeltaSeconds;
		if (Point.LookLeft <= 0.f)
		{
			// Noen faa soek per bilde. Punktene lages til ulik tid, saa de ser seg ikke om samtidig.
			constexpr float LookEvery = 0.3f;
			Point.LookLeft = LookEvery;
			FVector2f Enemy;
			Point.Goal = Find(Point.Home, Enemy) ? Point.Home + LimitLength(Enemy - Point.Home, Settings.FollowDrift) : Point.Position;
		}
		Point.Position += LimitLength(Point.Goal - Point.Position, Settings.FollowSpeed * DeltaSeconds);
	}
}

void FTrailSim::Step(float DeltaSeconds, const FVector2f& Player, FStrike Strike)
{
	if (!(DeltaSeconds > 0.f)) { return; }
	for (FTrailPoint& Point : Points) { Point.Age += DeltaSeconds; }
	for (FTrailPoint& Point : Embers) { Point.Age += DeltaSeconds; }

	if (LayLeft > 0.f)
	{
		// Punktene legges langs veien, med alderen de ville hatt ved smaa steg. Da er sporet likt ved alle bildefrekvenser.
		const float Laid = FMath::Min(DeltaSeconds, LayLeft);
		const FVector2f From = Head;
		const FVector2f Way = (Player - From) * (Laid / DeltaSeconds);
		const float Length = Way.Size();
		float Covered = Settings.Spacing - SincePoint;
		for (; Covered <= Length; Covered += Settings.Spacing)
		{
			const float Share = Covered / FMath::Max(Length, UE_SMALL_NUMBER);
			AddPoint(From + Way * Share, DeltaSeconds - Laid * Share, false);
		}
		SincePoint = Length - (Covered - Settings.Spacing);
		Head = From + Way;
		LayLeft -= Laid;
		if (LayLeft <= 0.f)
		{
			LayLeft = 0.f;
			AddPoint(Head, DeltaSeconds - Laid, true);
		}
	}

	int32 Burned = 0;
	while (Burned < Points.Num() && Points[Burned].Age >= Settings.Life) { ++Burned; }
	if (Burned > 0)
	{
		for (int32 Index = 0; Index < Burned; ++Index) { Embers.Add(Points[Index]); }
		Points.RemoveAt(0, Burned, EAllowShrinking::No);
	}
	int32 Cold = 0;
	while (Cold < Embers.Num() && Embers[Cold].Age >= Settings.Life + EmberTime) { ++Cold; }
	if (Cold > 0) { Embers.RemoveAt(0, Cold, EAllowShrinking::No); }

	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		const FTrailPoint& Point = Points[Index];
		const bool bNewest = Index == Points.Num() - 1;
		// Den nyeste delen gaar helt fram til spilleren. Et endepunkt slaar alene, for strekket foer det kan ha brent ut.
		Strike(Point.Position, Point.bEnd ? Point.Position : bNewest ? Head : Points[Index + 1].Position);
	}
}
