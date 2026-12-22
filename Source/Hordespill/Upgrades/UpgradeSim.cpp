#include "UpgradeSim.h"

void FUpgradeSim::Reset(int32 Seed)
{
	for (int32& Level : Taken) { Level = 0; }
	Random.Initialize(Seed);
	WithoutFive = 0;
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

TArray<EHordeUpgrade> FUpgradeSim::GetDeck() const
{
	TArray<EHordeUpgrade> Deck;
	for (int32 Index = 0; Index < static_cast<int32>(EHordeUpgrade::Count); ++Index)
	{
		const EHordeUpgrade Card = static_cast<EHordeUpgrade>(Index);
		if (Card != EHordeUpgrade::Mend && GetTaken(Card) < GetMaxLevel(Card)) { Deck.Add(Card); }
	}
	return Deck;
}

int32 FUpgradeSim::GetMaxStars(EHordeUpgrade Card) const
{
	return Card == EHordeUpgrade::Mend ? 5 : FMath::Clamp(2 + GetMaxLevel(Card) - GetTaken(Card), 3, 5);
}

void FUpgradeSim::DrawOffer()
{
	Offer.Reset();
	if (Waiting <= 0) { return; }
	TArray<EHordeUpgrade> Deck = GetDeck();
	while (Offer.Num() < UpgradeRules::CardsPerOffer && Deck.Num() > 0)
	{
		const int32 Pick = Random.RandRange(0, Deck.Num() - 1);
		Offer.Add({ Deck[Pick] });
		Deck.RemoveAt(Pick);
	}
	if (Offer.Num() < UpgradeRules::CardsPerOffer) { Offer.Add({ EHordeUpgrade::Mend }); }
	DrawStars();
}

void FUpgradeSim::DrawStars()
{
	const float Five = UpgradeRules::FiveStars + UpgradeRules::FiveStarsGrowth * WithoutFive;
	bool bFive = false;
	TArray<int32> Open;
	for (int32 Index = 0; Index < Offer.Num(); ++Index)
	{
		const float Roll = Random.FRand();
		const int32 Most = GetMaxStars(Offer[Index].Card);
		Offer[Index].Stars = FMath::Min(Most, Roll < Five ? 5 : Roll < Five + UpgradeRules::FourStars ? 4 : 3);
		bFive |= Offer[Index].Stars == 5;
		if (Most == 5) { Open.Add(Index); }
	}
	// Har ingen av kortene plass til tre nivaaer, venter garantien til neste tilbud.
	if (!bFive && WithoutFive + 1 >= UpgradeRules::FiveStarsBy && Open.Num() > 0)
	{
		Offer[Open[Random.RandRange(0, Open.Num() - 1)]].Stars = 5;
		bFive = true;
	}
	WithoutFive = bFive ? 0 : WithoutFive + 1;
}

bool FUpgradeSim::Choose(int32 Index, FUpgradeOffer& OutTaken)
{
	if (!Offer.IsValidIndex(Index)) { return false; }
	OutTaken = Offer[Index];
	int32& Level = Taken[static_cast<int32>(OutTaken.Card)];
	Level += OutTaken.GetLevels();
	// En kiste kan ha gitt nivaaer mens tilbudet laa der.
	if (GetMaxLevel(OutTaken.Card) > 0) { Level = FMath::Min(Level, GetMaxLevel(OutTaken.Card)); }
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

TArray<EHordeUpgrade> FUpgradeSim::GrantRandom(int32 Count)
{
	TArray<EHordeUpgrade> Granted;
	for (int32 Number = 0; Number < Count; ++Number)
	{
		const TArray<EHordeUpgrade> Deck = GetDeck();
		const EHordeUpgrade Card = Deck.Num() > 0 ? Deck[Random.RandRange(0, Deck.Num() - 1)] : EHordeUpgrade::Mend;
		++Taken[static_cast<int32>(Card)];
		Granted.Add(Card);
	}
	return Granted;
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
