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
	/** Sporet flyter mot fiender innen FollowSight, hoeyst FollowDrift fra der det ble lagt. 0 = ligger stille. */
	float FollowSpeed = 0.f;
	float FollowDrift = 0.f;
	float FollowSight = 0.f;
};

struct FBurstSettings
{
	float Cooldown = 9.f;
	float Radius = 420.f;
	float Damage = 12.f;
	/** I tillegg paa fiender som alt har samme element, saa det loenner seg aa legge spor foerst. */
	float Bonus = 8.f;
	float Knockback = 650.f;
	/** Smeller en gang til paa samme sted etter saa lenge. 0 = aldri. */
	float RepeatDelay = 0.f;
};

/** Nedkjoelingen til en evne. Gaar i spilltid, saa den staar stille i pause. */
struct FAbilityCooldown
{
	float Length = 1.f;
	/** Samlet for alle gangene som er brukt. */
	float Left = 0.f;
	/** Saa mange ganger kan den brukes paa rad. De lades en om gangen. */
	int32 Uses = 1;

	/** Tiden til den kan brukes igjen. */
	float GetWait() const { return FMath::Max(0.f, Left - Length * (Uses - 1)); }
	bool IsReady() const { return GetWait() <= 0.f; }
	/** Ganger den kan brukes naa. */
	int32 GetUsesLeft() const { return Length > 0.f ? FMath::Clamp(FMath::FloorToInt32(Uses - Left / Length + UE_KINDA_SMALL_NUMBER), 0, Uses) : Uses; }
	/** 0 rett etter bruk, 1 naar den er klar. */
	float GetFraction() const { return 1.f - FMath::Clamp(GetWait() / FMath::Max(0.01f, Length), 0.f, 1.f); }
	void Step(float DeltaSeconds) { Left = FMath::Max(0.f, Left - FMath::Max(0.f, DeltaSeconds)); }
	/** Ganger det som er igjen, for et kort som gjoer evnen raskere klar. */
	void Shorten(float Factor) { Left *= FMath::Clamp(Factor, 0.f, 1.f); }
	/** Starter nedkjoelingen. false hvis evnen ikke er klar. */
	bool TryUse()
	{
		if (!IsReady()) { return false; }
		Left += Length;
		return true;
	}
};

struct FTrailPoint
{
	FVector2f Position = FVector2f(0.f, 0.f);
	float Age = 0.f;
	/** Sporet slutter her. Neste punkt hoerer til et nytt. */
	bool bEnd = false;
	/** Der den ble lagt. */
	FVector2f Home = FVector2f(0.f, 0.f);
	/** Der den flyter, naar Follow har funnet en fiende. */
	FVector2f Goal = FVector2f(0.f, 0.f);
	float LookLeft = 0.f;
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

	/** Foer Step. Lar det som ligger, flyte mot fiendene Find finner fra et sted. Gjoer ingenting uten FollowSpeed. */
	void Follow(float DeltaSeconds, TFunctionRef<bool(const FVector2f& From, FVector2f& OutEnemy)> Find);

	/** Gjelder ogsaa sporet som alt ligger. */
	void SetSettings(const FTrailSettings& InSettings) { Settings = InSettings; }
	bool IsLaying() const { return LayLeft > 0.f; }
	/** Eldste foerst. Alt som staar her, skader. */
	const TArray<FTrailPoint>& GetPoints() const { return Points; }
	/** Det som har brent ut, til gloerne etter det. Skader ingen. Forsvinner EmberTime etter at skaden sluttet. */
	const TArray<FTrailPoint>& GetEmbers() const { return Embers; }
	static constexpr float EmberTime = 1.4f;
	const FTrailSettings& GetSettings() const { return Settings; }

private:
	void AddPoint(const FVector2f& Position, float Age, bool bEnd) { Points.Add({ Position, Age, bEnd, Position, Position, 0.f, Next++ }); }

	FTrailSettings Settings;
	TArray<FTrailPoint> Points;
	TArray<FTrailPoint> Embers;
	/** Enden av sporet akkurat naa. */
	FVector2f Head = FVector2f(0.f, 0.f);
	float LayLeft = 0.f;
	/** Tilbakelagt siden forrige punkt. */
	float SincePoint = 0.f;
	int32 Next = 0;
};
