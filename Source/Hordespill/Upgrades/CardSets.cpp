#include "CardSets.h"

#include "UpgradeSim.h"

EHordeSet SetRules::GetSet(EHordeUpgrade Card)
{
	switch (Card)
	{
	case EHordeUpgrade::Power:
	case EHordeUpgrade::Reach:
	case EHordeUpgrade::Potency: return EHordeSet::Attack;
	case EHordeUpgrade::Tempo:
	case EHordeUpgrade::Swift: return EHordeSet::Speed;
	default: return EHordeSet::Life;
	}
}

void SetRules::Apply(EHordeSet Set, FUpgradeFactors& Factors)
{
	switch (Set)
	{
	case EHordeSet::Attack: Factors.Damage *= Damage; break;
	case EHordeSet::Speed: Factors.AttackSpeed *= AttackSpeed; break;
	case EHordeSet::Life: Factors.MaxHealth *= MaxHealth; break;
	default: break;
	}
}

void FCardSets::Reset()
{
	for (int32& Count : Cards) { Count = 0; }
	Latest = EHordeSet::Count;
}

void FCardSets::Add(EHordeUpgrade Card)
{
	const EHordeSet Set = SetRules::GetSet(Card);
	int32& Count = Cards[static_cast<int32>(Set)];
	if (Count >= SetRules::Need) { return; }
	if (++Count == SetRules::Need) { Latest = Set; }
}

int32 FCardSets::GetNumDone() const
{
	int32 Done = 0;
	for (const int32 Count : Cards) { Done += Count >= SetRules::Need ? 1 : 0; }
	return Done;
}

void FCardSets::Apply(FUpgradeFactors& Factors) const
{
	for (int32 Index = 0; Index < SetRules::Num; ++Index)
	{
		if (Cards[Index] >= SetRules::Need) { SetRules::Apply(static_cast<EHordeSet>(Index), Factors); }
	}
}
