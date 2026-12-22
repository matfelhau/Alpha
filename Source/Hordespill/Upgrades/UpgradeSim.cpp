#include "UpgradeSim.h"

void FUpgradeSim::Reset(int32 Seed)
{
	for (int32& Level : Taken) { Level = 0; }
	Random.Initialize(Seed);
	DropChoices();
}

void FUpgradeSim::DropChoices()
{
	Offer.Reset();
	Waiting = 0;
}

void FUpgradeSim::AddLevels(int32 Levels)
{
	if (Levels <= 0) { return; }
	Waiting += Levels;
	if (!IsChoosing()) { DrawOffer(); }
}

void FUpgradeSim::DrawOffer()
{
	Offer.Reset();
	if (Waiting <= 0) { return; }
	TArray<EHordeUpgrade> Deck;
	for (int32 Index = 0; Index < static_cast<int32>(EHordeUpgrade::Count); ++Index)
	{
		const EHordeUpgrade Card = static_cast<EHordeUpgrade>(Index);
		if (Card != EHordeUpgrade::Mend && GetTaken(Card) < GetMaxLevel(Card)) { Deck.Add(Card); }
	}
	while (Offer.Num() < UpgradeRules::CardsPerOffer && Deck.Num() > 0)
	{
		const int32 Pick = Random.RandRange(0, Deck.Num() - 1);
		Offer.Add(Deck[Pick]);
		Deck.RemoveAt(Pick);
	}
	if (Offer.Num() < UpgradeRules::CardsPerOffer) { Offer.Add(EHordeUpgrade::Mend); }
}

bool FUpgradeSim::Choose(int32 Index, EHordeUpgrade& OutTaken)
{
	if (!Offer.IsValidIndex(Index)) { return false; }
	OutTaken = Offer[Index];
	++Taken[static_cast<int32>(OutTaken)];
	--Waiting;
	DrawOffer();
	return true;
}

bool FUpgradeSim::Grant(EHordeUpgrade Card)
{
	if (Card >= EHordeUpgrade::Mend || GetTaken(Card) >= GetMaxLevel(Card)) { return false; }
	++Taken[static_cast<int32>(Card)];
	return true;
}

FUpgradeFactors FUpgradeSim::GetFactors() const
{
	auto Factor = [this](EHordeUpgrade Card, float PerLevel) { return 1.f + PerLevel * GetTaken(Card); };
	FUpgradeFactors Result;
	Result.Damage = Factor(EHordeUpgrade::Power, UpgradeRules::Power);
	Result.AttackSpeed = Factor(EHordeUpgrade::Tempo, UpgradeRules::Tempo);
	Result.Area = Factor(EHordeUpgrade::Reach, UpgradeRules::Reach);
	Result.MoveSpeed = Factor(EHordeUpgrade::Swift, UpgradeRules::Swift);
	Result.PickupRadius = Factor(EHordeUpgrade::Magnet, UpgradeRules::Magnet);
	Result.MaxHealth = Factor(EHordeUpgrade::Vitality, UpgradeRules::Vitality);
	Result.EffectStrength = Factor(EHordeUpgrade::Potency, UpgradeRules::Potency);
	return Result;
}
