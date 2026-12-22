#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

/** Det fiender kan slippe. Nye typer: legg til her, i PickupRules (PickupSim.cpp) og i PickupLooks (PickupManager.cpp). */
enum class EPickupType : uint8
{
	Exp,
	/** Suger inn all EXP paa bakken naar hun tar den. Heter Lodestone i spillet, for Magnet er et kort. */
	Lodestone,
	Count
};

/** Hvordan en type oppfoerer seg paa bakken. */
struct FPickupRules
{
	/** Avstand der den begynner aa fly mot spilleren. */
	float AttractRadius = 260.f;
	/** Avstand der den regnes som plukket opp. */
	float CollectRadius = 48.f;
	/** Kan verdien slaas sammen med en annen av samme type naar det er fullt? */
	bool bCanMerge = true;
};

struct FPickup
{
	FVector2f Position = FVector2f(0.f, 0.f);
	FVector2f Velocity = FVector2f(0.f, 0.f);
	float Age = 0.f;
	/** Sekunder den har floeyet mot spilleren, negativ naar den ligger i ro. */
	float PullTime = -1.f;
	int32 Value = 1;
	/** Suges inn av PullAll, uansett hvor langt unna den ligger. */
	bool bCalled = false;
	/** Sekunder siden PullAll. */
	float CallTime = 0.f;
	EPickupType Type = EPickupType::Exp;
};

/** Ting som ligger paa bakken, i ren C++. XY i cm. */
class FPickupSim
{
public:
	static constexpr int32 MaxItems = 1500;
	static constexpr int32 MaxSplit = 5;
	/** Spretter ut av fienden saa lenge, og kan ikke plukkes opp foer det. */
	static constexpr float HopTime = 0.3f;

	/** Fra PullAll til alt er framme, uansett avstand. */
	static constexpr float PullAllSeconds = 1.6f;

	explicit FPickupSim(int32 Seed = 1) : Random(Seed) {}

	static const FPickupRules& GetRules(EPickupType Type);

	void Reset();
	/** Er det fullt, legges verdien til en som ligger der, saa ingenting gaar tapt. */
	void Drop(EPickupType Type, const FVector2f& Position, int32 Value);
	/** Deler verdien paa inntil MaxSplit biter, spredt innenfor Spread cm. */
	void DropSplit(EPickupType Type, const FVector2f& Position, int32 Value, float Spread);
	/** bCollect = false: alt ligger i ro, f.eks. etter doeden. Collected faar det som ble plukket opp. AttractFactor ganges med AttractRadius. */
	void Step(float DeltaSeconds, const FVector2f& PlayerPosition, bool bCollect, TArray<FPickup>& Collected, float AttractFactor = 1.f);

	/** All EXP som ligger paa bakken naa, flyr til spilleren. Det som faller etterpaa, blir liggende. Gir hvor mange som kommer. */
	int32 PullAll();
	/** Til det siste fra PullAll er framme. */
	bool IsPullingAll() const { return Called > 0; }

	int32 Num() const { return Items.Num(); }
	const TArray<FPickup>& GetItems() const { return Items; }

private:
	TArray<FPickup> Items;
	FRandomStream Random;
	int32 MergeCursor = 0;
	/** Hvor mange som har bCalled. */
	int32 Called = 0;
};

/** Naar en Lodestone faller. Tiden avgjoer, ikke antall drap, saa den er like sjelden i en liten og en stor horde. */
class FLodestoneDrop
{
public:
	static constexpr float FirstMin = 50.f;
	static constexpr float FirstMax = 90.f;
	/** Fra den forrige ble tatt. */
	static constexpr float NextMin = 80.f;
	static constexpr float NextMax = 140.f;

	explicit FLodestoneDrop(int32 Seed = 1) : Random(Seed) { Reset(); }
	void Reset() { Wait = Random.FRandRange(FirstMin, FirstMax); bOnGround = false; }
	void Step(float DeltaSeconds) { Wait -= bOnGround ? 0.f : DeltaSeconds; }
	/** En fiende doede. true: den slipper en. Det ligger aldri to samtidig. */
	bool TryDrop()
	{
		if (bOnGround || Wait > 0.f) { return false; }
		bOnGround = true;
		return true;
	}
	void NotifyTaken() { bOnGround = false; Wait = Random.FRandRange(NextMin, NextMax); }
	bool IsOnGround() const { return bOnGround; }
	/** Til bilder og proeving. */
	void SetWait(float Seconds) { Wait = Seconds; }

private:
	FRandomStream Random;
	float Wait = 0.f;
	bool bOnGround = false;
};

/** Erfaring og nivaa i en runde. */
class FExpProgress
{
public:
	void Reset(int32 StartLevel = 1) { Level = StartLevel; Exp = 0; }
	/** Returnerer hvor mange nivaaer det ga. Resten tas med videre. */
	int32 Add(int32 Amount);
	/** EXP som trengs for aa komme fra Level til Level + 1. */
	static int32 ToNext(int32 Level);

	int32 GetLevel() const { return Level; }
	int32 GetExp() const { return Exp; }
	float GetFraction() const { return static_cast<float>(Exp) / ToNext(Level); }

private:
	int32 Level = 1;
	int32 Exp = 0;
};
