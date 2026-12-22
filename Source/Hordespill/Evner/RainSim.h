#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

/** Alle tallene til Drizzle, grunnangrepet: regn over fiendene, og dammer der hun gaar. */
struct FDrizzleSettings
{
	float Interval = 0.55f;
	/** Saa langt unna kan regnet falle, og saa bredt er det. */
	float Range = 520.f;
	float Radius = 160.f;
	/** Fra skyen kommer til regnet treffer. */
	float FallTime = 0.22f;
	float Damage = 10.f;
	/** Regnet til en hjelper. */
	float HelperRadius = 380.f;
	float HelperDamage = 14.f;

	float PuddleSpacing = 105.f;
	float PuddleRadius = 85.f;
	float PuddleTime = 8.f;
	float PuddleDamage = 1.5f;
	/** Hoeyst saa ofte skader dammene den samme fienden. */
	float PuddleInterval = 0.5f;
};

/** Alle tallene til Stillwater, Q-evnen. */
struct FStillwaterSettings
{
	float Cooldown = 8.f;
	/** Ringen er sluttet naar hun er saa naer en av de gamle dammene. */
	float CloseDistance = 200.f;
	int32 MinPuddles = 9;
	/** En ring med radius rundt 200 cm. */
	float MinArea = 125000.f;
	float Time = 6.f;
	float Damage = 4.f;
	float Interval = 0.5f;
};

/** Alle tallene til First Frost, E-evnen. */
struct FFirstFrostSettings
{
	float Cooldown = 10.f;
	/** Saa lenge staar de i is foer de foerste knuses. */
	float FreezeTime = 0.45f;
	/** Knusingen brer seg utover fra henne, og de siste knuses innen MaxSpread. */
	float Speed = 3000.f;
	float MaxSpread = 0.45f;
	float Damage = 28.f;
	/** Andelen av livet store fiender mister i tillegg. Gjelder ikke bosser. */
	float HealthShare = 0.2f;

	float GetDamage(float MaxHealth, float Factor, bool bBoss) const { return Damage * Factor + (bBoss ? 0.f : HealthShare * MaxHealth); }
};

struct FPuddle
{
	FVector2f Position = FVector2f(0.f, 0.f);
	float Age = 0.f;
	/** Henger ikke sammen med den forrige, for eksempel etter et langt hopp. */
	bool bFirst = false;
};

/** Sporet av dammer, og innsjoeen det blir naar hun slutter ringen. */
class HORDESPILL_API FPuddleSim
{
public:
	static constexpr int32 MaxPuddles = 96;

	void Reset() { Puddles.Reset(); Lake.Reset(); LakeAge = -1.f; }
	/** Leggers en dam naar hun har gaatt langt nok. bWalking = false lar bare dammene toerke. */
	void Step(float DeltaSeconds, const FVector2f& Player, bool bWalking);
	/** Strike kalles i fast takt mens innsjoeen finnes. */
	void StepLake(float DeltaSeconds, TFunctionRef<void()> Strike);

	/** Den eldste dammen i en sluttet ring, eller INDEX_NONE. */
	int32 FindRing(const FVector2f& Player) const;
	/** Gjoer ringen til en innsjoe. false naar det ikke er noen. */
	bool Close(const FVector2f& Player);
	bool IsInLake(const FVector2f& Point, float Radius) const;

	const TArray<FPuddle>& GetPuddles() const { return Puddles; }
	const TArray<FVector2f>& GetLake() const { return Lake; }
	bool HasLake() const { return LakeAge >= 0.f; }
	/** En sirkel som dekker hele innsjoeen. */
	const FVector2f& GetLakeCenter() const { return LakeCenter; }
	float GetLakeRadius() const { return LakeRadius; }
	/** 0..1: fylles, og toerker inn. */
	float GetLakeSize() const;

	const FDrizzleSettings& GetDrizzle() const { return Drizzle; }
	const FStillwaterSettings& GetStillwater() const { return Stillwater; }

private:
	float GetArea(int32 First) const;

	FDrizzleSettings Drizzle;
	FStillwaterSettings Stillwater;
	TArray<FPuddle> Puddles;
	TArray<FVector2f> Lake;
	FVector2f LakeCenter = FVector2f(0.f, 0.f);
	float LakeRadius = 0.f;
	float LakeAge = -1.f;
	float SinceStrike = 0.f;
};

/** Isen i First Frost. Husker hvem som ble frosset, paa tegneplassen, for indeksene i horden flytter seg. */
class HORDESPILL_API FFrostSim
{
public:
	struct FFrozen
	{
		int32 Slot = INDEX_NONE;
		FVector2f Position = FVector2f(0.f, 0.f);
		/** Sekunder etter starten. */
		float Time = 0.f;
	};

	void Reset() { Frozen.Reset(); Next = 0; }
	void Begin(const FVector2f& Center, TArray<FFrozen>&& Wet);
	/** Shatter kalles for hver som knuses i dette bildet. */
	void Step(float DeltaSeconds, TFunctionRef<void(const FFrozen&)> Shatter);
	bool IsRunning() const { return Next < Frozen.Num(); }
	/** De som fortsatt staar i is. */
	TConstArrayView<FFrozen> GetFrozen() const { return TConstArrayView<FFrozen>(Frozen.GetData() + Next, Frozen.Num() - Next); }
	float GetAge() const { return Age; }
	const FFirstFrostSettings& GetSettings() const { return Settings; }

private:
	FFirstFrostSettings Settings;
	TArray<FFrozen> Frozen;
	int32 Next = 0;
	float Age = 0.f;
};
