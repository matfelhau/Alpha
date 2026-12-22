#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

/** Alle tallene for sporet (Q) og pulsen (E). */
struct FTrailSettings
{
	float Cooldown = 7.f;
	/** Halve bredden. */
	float Radius = 75.f;
	/** Hvor lenge sporet legges, og hvor lenge hver del varer. */
	float LayTime = 2.f;
	float Life = 4.f;
	float Damage = 4.f;
	/** Sekunder mellom hver skade paa samme fiende. */
	float Interval = 0.5f;
	float Spacing = 60.f;
};

struct FBurstSettings
{
	float Cooldown = 9.f;
	float Radius = 420.f;
	float Damage = 12.f;
	/** I tillegg paa fiender som alt har samme element, saa det loenner seg aa legge spor foerst. */
	float Bonus = 8.f;
	float Knockback = 650.f;
};

/** Nedkjoelingen til en evne. Gaar i spilltid, saa den staar stille i pause. */
struct FAbilityCooldown
{
	float Length = 1.f;
	float Left = 0.f;

	bool IsReady() const { return Left <= 0.f; }
	/** 0 rett etter bruk, 1 naar den er klar. */
	float GetFraction() const { return 1.f - FMath::Clamp(Left / FMath::Max(0.01f, Length), 0.f, 1.f); }
	void Step(float DeltaSeconds) { Left = FMath::Max(0.f, Left - FMath::Max(0.f, DeltaSeconds)); }
	/** Starter nedkjoelingen. false hvis evnen ikke er klar. */
	bool TryUse()
	{
		if (!IsReady()) { return false; }
		Left = Length;
		return true;
	}
};

struct FTrailPoint
{
	FVector2f Position = FVector2f(0.f, 0.f);
	float Age = 0.f;
	/** Sporet slutter her. Neste punkt hoerer til et nytt. */
	bool bEnd = false;
	/** Nummeret i rekken. Til tegning, for plassen i listen endrer seg naar de eldste forsvinner. */
	int32 Number = 0;
};

/** Ren simulering av sporet bak spilleren. */
class FTrailSim
{
public:
	/** Skal skade alle som beroerer strekket. */
	using FStrike = TFunctionRef<void(const FVector2f& Start, const FVector2f& End)>;

	explicit FTrailSim(const FTrailSettings& InSettings = FTrailSettings()) : Settings(InSettings) {}

	void Reset();
	void Begin(const FVector2f& Position);
	/** Avslutter leggingen, for eksempel naar spilleren doer. Det som ligger, brenner ut. */
	void End();
	/** Player er der spilleren staar naa. Deretter slaar alle strekkene som fortsatt varer. */
	void Step(float DeltaSeconds, const FVector2f& Player, FStrike Strike);

	bool IsLaying() const { return LayLeft > 0.f; }
	/** Eldste foerst. */
	const TArray<FTrailPoint>& GetPoints() const { return Points; }
	const FTrailSettings& GetSettings() const { return Settings; }

private:
	void AddPoint(const FVector2f& Position, float Age, bool bEnd) { Points.Add({ Position, Age, bEnd, Next++ }); }

	FTrailSettings Settings;
	TArray<FTrailPoint> Points;
	/** Enden av sporet akkurat naa. */
	FVector2f Head = FVector2f(0.f, 0.f);
	float LayLeft = 0.f;
	/** Tilbakelagt siden forrige punkt. */
	float SincePoint = 0.f;
	int32 Next = 0;
};
