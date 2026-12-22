#include "UpgradeSim.h"

void FUpgradeSim::Reset(int32 Seed)
{
	for (int32& Level : Taken) { Level = 0; }
	Random.Initialize(Seed);
	WithoutFive = 0;
	NumElements = 0;
	NumOffers = 0;
	bElementTaken = false;
	FusionNeeds = EHordeUpgrade::Count;
	bFused = false;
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

void FUpgradeSim::Give(EHordeUpgrade Card, int32 Levels)
{
	int32& Level = Taken[static_cast<int32>(Card)];
	Level += Levels;
	if (GetMaxLevel(Card) > 0) { Level = FMath::Min(Level, GetMaxLevel(Card)); }
}

bool FUpgradeSim::IsFusionReady() const
{
	return FusionNeeds != EHordeUpgrade::Count && !bFused && GetTaken(FusionNeeds) >= GetMaxLevel(FusionNeeds);
}

FUpgradeOffer FUpgradeSim::MakeFusion() const
{
	FUpgradeOffer Card;
	Card.Card = FusionNeeds;
	Card.Stars = 5;
	Card.bFusion = true;
	return Card;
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
	++NumOffers;
	if (IsElementReady())
	{
		FUpgradeOffer Card;
		Card.Stars = 4;
		Card.Element = Random.RandRange(0, NumElements - 1);
		Offer.Add(Card);
	}
	if (IsFusionReady()) { Offer.Add(MakeFusion()); }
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

bool FUpgradeSim::IsElementReady() const
{
	return NumElements > 0 && !bElementTaken && NumOffers >= UpgradeRules::ElementFrom && (NumOffers - UpgradeRules::ElementFrom) % UpgradeRules::ElementEvery == 0;
}

void FUpgradeSim::DrawStars()
{
	const float Five = UpgradeRules::FiveStars + UpgradeRules::FiveStarsGrowth * WithoutFive;
	bool bFive = false;
	TArray<int32> Open;
	for (int32 Index = 0; Index < Offer.Num(); ++Index)
	{
		if (Offer[Index].IsElement()) { continue; }
		// Fusion har alltid fem stjerner, og bruker ikke opp garantien.
		if (Offer[Index].bFusion) { continue; }
		Offer[Index].Stars = RollStars(Offer[Index].Card, Five);
		bFive |= Offer[Index].Stars == 5;
		if (GetMaxStars(Offer[Index].Card) == 5) { Open.Add(Index); }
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
	if (OutTaken.IsElement())
	{
		// Gir ingen nivaaer.
		bElementTaken = true;
		--Waiting;
		DrawOffer();
		return true;
	}
	bFused |= OutTaken.bFusion;
	// En kiste kan ha gitt nivaaer mens tilbudet laa der, saa taket gjelder ogsaa her.
	Give(OutTaken.Card, OutTaken.GetLevels());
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

TArray<FUpgradeOffer> FUpgradeSim::GrantRandom(int32 Count, float FourStars, float FiveStars)
{
	TArray<FUpgradeOffer> Granted;
	bool bOffered = false;
	for (const FUpgradeOffer& Entry : Offer) { bOffered |= Entry.bFusion; }
	for (int32 Number = 0; Number < Count; ++Number)
	{
		if (!bOffered && IsFusionReady())
		{
			bFused = true;
			Granted.Add(MakeFusion());
			continue;
		}
		const TArray<EHordeUpgrade> Deck = GetDeck();
		TArray<EHordeUpgrade> Fresh;
		for (const EHordeUpgrade Card : Deck)
		{
			bool bNew = true;
			for (const FUpgradeOffer& Given : Granted) { bNew &= Given.Card != Card; }
			if (bNew) { Fresh.Add(Card); }
		}
		const TArray<EHordeUpgrade>& From = Fresh.Num() > 0 ? Fresh : Deck;
		FUpgradeOffer Gift;
		Gift.Card = From.Num() > 0 ? From[Random.RandRange(0, From.Num() - 1)] : EHordeUpgrade::Mend;
		Gift.Stars = RollStars(Gift.Card, FiveStars, FourStars);
		Taken[static_cast<int32>(Gift.Card)] += Gift.GetLevels();
		Granted.Add(Gift);
	}
	return Granted;
}

int32 FUpgradeSim::RollStars(EHordeUpgrade Card, float Five, float Four)
{
	const float Roll = Random.FRand();
	return FMath::Min(GetMaxStars(Card), Roll < Five ? 5 : Roll < Five + Four ? 4 : 3);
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
