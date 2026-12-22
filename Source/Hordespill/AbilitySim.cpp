#include "AbilitySim.h"

void FTrailSim::Reset()
{
	Points.Reset();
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

void FTrailSim::Step(float DeltaSeconds, const FVector2f& Player, FStrike Strike)
{
	if (!(DeltaSeconds > 0.f)) { return; }
	for (FTrailPoint& Point : Points) { Point.Age += DeltaSeconds; }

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
	if (Burned > 0) { Points.RemoveAt(0, Burned, EAllowShrinking::No); }

	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		const FTrailPoint& Point = Points[Index];
		const bool bNewest = Index == Points.Num() - 1;
		// Den nyeste delen gaar helt fram til spilleren. Et endepunkt slaar alene, for strekket foer det kan ha brent ut.
		Strike(Point.Position, Point.bEnd ? Point.Position : bNewest ? Head : Points[Index + 1].Position);
	}
}
