#pragma once

#include "CoreMinimal.h"

enum class EHordeUpgrade : uint8;
struct FUpgradeFactors;

/** Tre kort av samme slag gir en liten, fast fordel ut runden. Hvert sett kan bare fullfoeres en gang. */
enum class EHordeSet : uint8
{
	Attack,
	Speed,
	Life,
	Count
};

/** Alle tallene for settene. De er med vilje mindre enn ett nivaa av de sterkeste kortene. */
namespace SetRules
{
	inline constexpr int32 Num = static_cast<int32>(EHordeSet::Count);
	inline constexpr int32 Need = 3;
	inline constexpr float Damage = 1.10f;
	inline constexpr float AttackSpeed = 1.08f;
	inline constexpr float MaxHealth = 1.15f;

	HORDESPILL_API EHordeSet GetSet(EHordeUpgrade Card);
	HORDESPILL_API void Apply(EHordeSet Set, FUpgradeFactors& Factors);
}

/** Hvor mange kort spilleren har tatt av hvert slag. Stjernene teller ikke: ett kort er ett kort. */
class HORDESPILL_API FCardSets
{
public:
	void Reset();
	void Add(EHordeUpgrade Card);
	/** 0 til SetRules::Need. */
	int32 GetCount(EHordeSet Set) const { return Cards[static_cast<int32>(Set)]; }
	bool IsDone(EHordeSet Set) const { return GetCount(Set) >= SetRules::Need; }
	int32 GetNumDone() const;
	/** Det siste settet som ble fullt. Count naar ingen er det. */
	EHordeSet GetLatest() const { return Latest; }
	void Apply(FUpgradeFactors& Factors) const;

private:
	int32 Cards[SetRules::Num] = {};
	EHordeSet Latest = EHordeSet::Count;
};
