#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"
#include "Templates/Function.h"

/** Ren simulering av ildkuler, gnister og poff. Kjenner verken UObject eller UWorld, saa den kan testes alene. */

struct FFireballSettings
{
	float Speed = 1700.f;
	float Range = 1500.f;
	/** Sekunder mellom skudd. */
	float Interval = 1.f / 3.f;
	/** Lengste tid vi sikter foran maalet. */
	float MaxLeadTime = 0.6f;
	/** Kula synker fra haanden mot denne hoeyden. */
	float FlightHeight = 65.f;
};

/** Svar fra kollisjonskallet. */
struct FFireballHit
{
	bool bHit = false;
	bool bKilled = false;
	FVector Location = FVector::ZeroVector;
};

struct FFireball
{
	bool bActive = false;
	/** Doer ut uten aa treffe noe mer. */
	bool bFading = false;
	FVector Position = FVector::ZeroVector;
	/** Start paa neste kollisjonsstrekk. */
	FVector SweepStart = FVector::ZeroVector;
	/** Enhetsvektor i XY. */
	FVector Direction = FVector::ForwardVector;
	float Travelled = 0.f;
	float Age = 0.f;
	/** 1 = full stoerrelse, 0 = borte. */
	float Fade = 1.f;
	/** Fase for flakking. */
	float Phase = 0.f;
};

struct FFireSpark
{
	FVector Position = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
	float Age = 0.f;
	/** Age >= Life betyr ledig. */
	float Life = 0.f;
	float Size = 0.f;
	bool IsAlive() const { return Age < Life; }
};

/** Kort ildpoff. Bare visuell. */
struct FFirePuff
{
	FVector Position = FVector::ZeroVector;
	float Age = 0.f;
	float Life = 0.f;
	float Size = 0.f;
	float Phase = 0.f;
	bool IsAlive() const { return Age < Life; }
};

struct FFireballStepResult
{
	int32 Hits = 0;
	int32 Kills = 0;
	FVector LastHitLocation = FVector::ZeroVector;
};

class FFireballSim
{
public:
	static constexpr int32 MaxBalls = 32;
	static constexpr int32 MaxSparks = 256;
	static constexpr int32 MaxPuffs = 16;

	using FCollide = TFunctionRef<FFireballHit(const FVector& Start, const FVector& End)>;

	explicit FFireballSim(const FFireballSettings& InSettings = FFireballSettings());

	void Reset();

	/** Skuddtakt. true hvis det skal skytes naa; hoeyst ett skudd per kall. */
	bool TickTrigger(float DeltaSeconds, bool bHasTarget);

	/** Punktet maalet er i naar kula kommer fram, med begrenset ledetid. */
	static FVector PredictAimPoint(const FVector& Origin, const FVector& Target, const FVector& TargetVelocity, float Speed, float MaxLeadTime);

	/** SweepFrom er der foerste kollisjonsstrekk starter, saa fiender helt inntil spilleren ogsaa treffes. false hvis poolen er full. */
	bool Fire(const FVector& Origin, const FVector& Direction, const FVector& SweepFrom);

	using FFindPull = TFunctionRef<bool(const FVector& From, FVector& OutTarget)>;
	/** Svinger kulene i lufta mot det FindPull gir, hoeyst Turn radianer per sekund. Farten er den samme. Kalles foer Step. */
	void Steer(float DeltaSeconds, float Turn, FFindPull FindPull);

	/** Flytter alt. Collide kalles med hele strekket hver kule har flyttet seg. */
	FFireballStepResult Step(float DeltaSeconds, FCollide Collide);

	/** Kulene i lufta krymper bort uten aa treffe mer. */
	void FadeOutBalls();

	int32 GetActiveBallCount() const;
	const TArray<FFireball>& GetBalls() const { return Balls; }
	const TArray<FFireSpark>& GetSparks() const { return Sparks; }
	const TArray<FFirePuff>& GetPuffs() const { return Puffs; }
	const FFireballSettings& GetSettings() const { return Settings; }
	/** Sekunder til neste skudd kan gaa. */
	float GetCooldown() const { return Cooldown; }

private:
	void StepEffects(float DeltaSeconds);
	void SpawnImpact(const FVector& Location, const FVector& Direction, bool bKilled);
	void SpawnSparks(const FVector& Location, const FVector& Direction, int32 Count, float Speed, float Size);
	float RandomRange(float Min, float Max) { return Min + (Max - Min) * Random.FRand(); }

	FFireballSettings Settings;
	TArray<FFireball> Balls;
	TArray<FFireSpark> Sparks;
	TArray<FFirePuff> Puffs;
	int32 NextSpark = 0;
	int32 NextPuff = 0;
	float Cooldown = 0.f;
	FRandomStream Random;
};
