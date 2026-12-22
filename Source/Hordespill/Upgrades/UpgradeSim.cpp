#include "UpgradeSim.h"

void FUpgradeSim::Reset(int32 Seed)
{
	for (int32& Level : Taken) { Level = 0; }
	Sets.Reset();
	Random.Initialize(Seed);
	WithoutFive = 0;
	NumElements = 0;
	NumOffers = 0;
	bElementTaken = false;
	FusionNeeds = EHordeUpgrade::Count;
	bFused = false;
	Specials.Reset();
	SpecialDeck.Reset();
	SpecialDue.Reset();
	for (bool& bGone : Banished) { bGone = false; }
	bHolding = false;
	RerollsLeft = UpgradeRules::Rerolls;
	BanishesLeft = UpgradeRules::Banishes;
	HoldsLeft = UpgradeRules::Holds;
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
		if (Card != EHordeUpgrade::Mend && !Banished[Index] && GetTaken(Card) < GetMaxLevel(Card)) { Deck.Add(Card); }
	}
	return Deck;
}

int32 FUpgradeSim::GetMaxStars(EHordeUpgrade Card) const
{
	return Card == EHordeUpgrade::Mend ? 5 : FMath::Clamp(2 + GetMaxLevel(Card) - GetTaken(Card), 3, 5);
}

void FUpgradeSim::DrawOffer(const TArray<FUpgradeOffer>& Replaced)
{
	Offer.Reset();
	if (Waiting <= 0) { return; }
	const FUpgradeOffer* Kept = Replaced.FindByPredicate([](const FUpgradeOffer& Entry) { return Entry.IsElement() || Entry.IsSpecial(); });
	if (Kept) { Offer.Add(*Kept); }
	// Reroll er det samme valget, og teller ikke.
	if (Replaced.Num() == 0) { ++NumOffers; }
	if (Replaced.Num() == 0 && IsElementReady())
	{
		FUpgradeOffer Card;
		Card.Stars = 4;
		Card.Element = Random.RandRange(0, NumElements - 1);
		Offer.Add(Card);
	}
	if (IsFusionReady()) { Offer.Add(MakeFusion()); }
	if (Replaced.Num() == 0) { DrawSpecial(); }
	TArray<EHordeUpgrade> Deck = GetDeck();
	// Det sparte kortet kommer en gang, hvis det fortsatt er plass til flere nivaaer.
	if (bHolding && Deck.Contains(Held.Card))
	{
		Held.Stars = FMath::Min(Held.Stars, GetMaxStars(Held.Card));
		Offer.Add(Held);
		Deck.Remove(Held.Card);
	}
	bHolding = false;
	const int32 FirstNew = Offer.Num();
	TArray<EHordeUpgrade> Later;
	for (const FUpgradeOffer& Entry : Replaced)
	{
		if (IsLeveled(Entry) && Deck.Remove(Entry.Card) > 0) { Later.Add(Entry.Card); }
	}
	while (Offer.Num() < UpgradeRules::CardsPerOffer && Deck.Num() + Later.Num() > 0)
	{
		TArray<EHordeUpgrade>& From = Deck.Num() > 0 ? Deck : Later;
		const int32 Pick = Random.RandRange(0, From.Num() - 1);
		Offer.Add({ From[Pick] });
		From.RemoveAt(Pick);
	}
	if (Offer.Num() < UpgradeRules::CardsPerOffer) { Offer.Add({ EHordeUpgrade::Mend }); }
	DrawStars(FirstNew);
}

void FUpgradeSim::AddSpecial(int32 Card, bool bNow)
{
	if (Card == INDEX_NONE || Specials.Contains(Card)) { return; }
	SpecialDeck.AddUnique(Card);
	if (bNow) { SpecialDue.AddUnique(Card); }
}

void FUpgradeSim::DrawSpecial()
{
	// Aldri sammen med Fusion eller et element, saa det alltid ligger to vanlige kort ved siden av.
	if (Offer.Num() > 0 || SpecialDeck.Num() == 0) { return; }
	FUpgradeOffer Card;
	Card.Stars = SpecialRules::Stars;
	if (SpecialDue.Num() > 0)
	{
		Card.Special = SpecialDue[0];
		SpecialDue.RemoveAt(0);
	}
	else if (NumOffers >= SpecialRules::From && Random.FRand() < SpecialRules::Chance) { Card.Special = SpecialDeck[Random.RandRange(0, SpecialDeck.Num() - 1)]; }
	else { return; }
	Offer.Add(Card);
}

bool FUpgradeSim::IsElementReady() const
{
	return NumElements > 0 && !bElementTaken && NumOffers >= UpgradeRules::ElementFrom && (NumOffers - UpgradeRules::ElementFrom) % UpgradeRules::ElementEvery == 0;
}

void FUpgradeSim::DrawStars(int32 First)
{
	const float Five = UpgradeRules::FiveStars + UpgradeRules::FiveStarsGrowth * WithoutFive;
	bool bFive = false;
	TArray<int32> Open;
	// Fusion har alltid fem stjerner, og bruker ikke opp garantien.
	for (int32 Index = First; Index < Offer.Num(); ++Index)
	{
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
	if (OutTaken.IsSpecial())
	{
		Specials.Add(OutTaken.Special);
		SpecialDeck.Remove(OutTaken.Special);
		SpecialDue.Remove(OutTaken.Special);
		--Waiting;
		DrawOffer();
		return true;
	}
	bFused |= OutTaken.bFusion;
	// Tar spilleren det sparte kortet likevel, er ikke Hold brukt.
	if (bHolding && IsLeveled(OutTaken) && Held.Card == OutTaken.Card)
	{
		bHolding = false;
		++HoldsLeft;
	}
	// En kiste kan ha gitt nivaaer mens tilbudet laa der, saa taket gjelder ogsaa her.
	Give(OutTaken.Card, OutTaken.GetLevels());
	if (!OutTaken.bFusion) { Sets.Add(OutTaken.Card); }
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

bool FUpgradeSim::Reroll()
{
	if (!IsChoosing() || RerollsLeft <= 0) { return false; }
	--RerollsLeft;
	// Et kort som er spart, venter til neste nivaa.
	const bool bKeep = bHolding;
	bHolding = false;
	const TArray<FUpgradeOffer> Before = Offer;
	DrawOffer(Before);
	bHolding = bKeep;
	return true;
}

bool FUpgradeSim::Banish(int32 Index)
{
	if (!Offer.IsValidIndex(Index) || BanishesLeft <= 0 || !IsLeveled(Offer[Index])) { return false; }
	--BanishesLeft;
	const EHordeUpgrade Gone = Offer[Index].Card;
	Banished[static_cast<int32>(Gone)] = true;
	if (bHolding && Held.Card == Gone)
	{
		bHolding = false;
		++HoldsLeft;
	}
	TArray<EHordeUpgrade> Deck = GetDeck();
	bool bHasMend = false;
	for (const FUpgradeOffer& Entry : Offer)
	{
		if (IsLeveled(Entry)) { Deck.Remove(Entry.Card); }
		bHasMend |= Entry.Card == EHordeUpgrade::Mend;
	}
	if (Deck.Num() == 0 && bHasMend) { Offer.RemoveAt(Index); return true; }
	FUpgradeOffer& Fresh = Offer[Index];
	Fresh.Card = Deck.Num() > 0 ? Deck[Random.RandRange(0, Deck.Num() - 1)] : EHordeUpgrade::Mend;
	Fresh.Stars = RollStars(Fresh.Card, UpgradeRules::FiveStars);
	return true;
}

bool FUpgradeSim::Hold(int32 Index)
{
	if (!Offer.IsValidIndex(Index) || HoldsLeft <= 0 || bHolding || !IsLeveled(Offer[Index])) { return false; }
	--HoldsLeft;
	Held = Offer[Index];
	bHolding = true;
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
		Sets.Add(Gift.Card);
		Granted.Add(Gift);
	}
	return Granted;
}

int32 FUpgradeSim::RollStars(EHordeUpgrade Card, float Five, float Four)
{
	const float Roll = Random.FRand();
	return FMath::Min(GetMaxStars(Card), Roll < Five ? 5 : Roll < Five + Four ? 4 : 3);
}

float UpgradeRules::GetPerLevel(EHordeUpgrade Card)
{
	switch (Card)
	{
	case EHordeUpgrade::Power: return Power;
	case EHordeUpgrade::Tempo: return Tempo;
	case EHordeUpgrade::Reach: return Reach;
	case EHordeUpgrade::Swift: return Swift;
	case EHordeUpgrade::Magnet: return Magnet;
	case EHordeUpgrade::Vitality: return Vitality;
	case EHordeUpgrade::Potency: return Potency;
	default: return Mend;
	}
}

int32 UpgradeRules::GetPercent(EHordeUpgrade Card, int32 Levels)
{
	return FMath::RoundToInt32(GetPerLevel(Card) * Levels * 100.f);
}

FName UpgradeRules::GetGoodWith(EHordeUpgrade Card, const TArray<FName>& Abilities)
{
	struct FMatch { EHordeUpgrade Card; const TCHAR* Ability; };
	// Den foerste figuren har, vises. Nesten alt hjelper litt, saa her staar bare det som merkes best.
	static const FMatch Matches[] = {
		{ EHordeUpgrade::Power, TEXT("Burst") },
		{ EHordeUpgrade::Power, TEXT("Harvest") },
		{ EHordeUpgrade::Power, TEXT("Flashpoint") },
		{ EHordeUpgrade::Tempo, TEXT("PowerChord") },
		{ EHordeUpgrade::Tempo, TEXT("PetalRing") },
		{ EHordeUpgrade::Reach, TEXT("RadiantArc") },
		{ EHordeUpgrade::Reach, TEXT("Reap") },
		{ EHordeUpgrade::Reach, TEXT("FlareKick") },
		{ EHordeUpgrade::Potency, TEXT("Trail") },
		{ EHordeUpgrade::Potency, TEXT("PowerChord") },
		{ EHordeUpgrade::Potency, TEXT("Overgrowth") },
		{ EHordeUpgrade::Potency, TEXT("WildfireDash") },
		{ EHordeUpgrade::Potency, TEXT("PetalRing") },
	};
	for (const FMatch& Match : Matches)
	{
		if (Match.Card != Card) { continue; }
		for (const FName& Ability : Abilities) { if (Ability == Match.Ability) { return Ability; } }
	}
	return FName();
}

FUpgradeFactors FUpgradeSim::GetFactors() const
{
	auto Factor = [this](EHordeUpgrade Card) { return 1.f + UpgradeRules::GetPerLevel(Card) * GetTaken(Card); };
	FUpgradeFactors Result;
	Result.Damage = Factor(EHordeUpgrade::Power);
	Result.AttackSpeed = Factor(EHordeUpgrade::Tempo);
	Result.Area = Factor(EHordeUpgrade::Reach);
	Result.MoveSpeed = Factor(EHordeUpgrade::Swift);
	Result.PickupRadius = Factor(EHordeUpgrade::Magnet);
	Result.MaxHealth = Factor(EHordeUpgrade::Vitality);
	Result.EffectStrength = Factor(EHordeUpgrade::Potency);
	Sets.Apply(Result);
	for (const int32 Card : Specials) { SpecialRules::Apply(Card, Result); }
	return Result;
}
