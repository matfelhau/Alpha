#include "SpecialCards.h"

#include "UpgradeSim.h"

TConstArrayView<FSpecialCard> SpecialRules::GetCards()
{
	using EKind = ESpecialKind;
	using EEffect = ESpecialEffect;
	static const FSpecialCard Cards[] = {
		{ TEXT("SecondDawn"), EKind::Signature, EEffect::Twice, TEXT("aurora"), TEXT("Burst"), TEXT("Second Dawn") },
		{ TEXT("OneMoreSong"), EKind::Signature, EEffect::ExtraRing, TEXT("lyric"), TEXT("Encore"), TEXT("One More Song") },
		{ TEXT("EarlySpring"), EKind::Signature, EEffect::Sooner, TEXT("juniper"), TEXT("Overgrowth"), TEXT("Early Spring") },
		{ TEXT("QuickMatch"), EKind::Signature, EEffect::Sooner, TEXT("tamsin"), TEXT("Flashpoint"), TEXT("Quick Match") },
		{ TEXT("LongSummer"), EKind::Signature, EEffect::Sooner, TEXT("clementine"), TEXT("GoldenHour"), TEXT("Long Summer") },
		{ TEXT("BlackIce"), EKind::Signature, EEffect::Sooner, TEXT("isolde"), TEXT("FirstFrost"), TEXT("Black Ice") },
		{ TEXT("StolenMinute"), EKind::Signature, EEffect::Sooner, TEXT("sable"), TEXT("BorrowedTime"), TEXT("Stolen Minute") },
		{ TEXT("QuickHand"), EKind::Signature, EEffect::Sooner, TEXT("odette"), TEXT("SecondDraft"), TEXT("Quick Hand") },

		{ TEXT("EarlyLight"), EKind::Helper, EEffect::HelperTwice, TEXT("aurora"), TEXT("Burst"), TEXT("Early Light") },
		{ TEXT("CurtainCall"), EKind::Helper, EEffect::HelperTwice, TEXT("lyric"), TEXT("Encore"), TEXT("Curtain Call") },
		{ TEXT("FreshCuttings"), EKind::Helper, EEffect::HelperSooner, TEXT("juniper"), TEXT("Overgrowth"), TEXT("Fresh Cuttings") },
		{ TEXT("ShortFuse"), EKind::Helper, EEffect::HelperSooner, TEXT("tamsin"), TEXT("Flashpoint"), TEXT("Short Fuse") },
		{ TEXT("OpenGate"), EKind::Helper, EEffect::HelperSooner, TEXT("clementine"), TEXT("SafeGarden"), TEXT("Open Gate") },
		{ TEXT("SteadyRain"), EKind::Helper, EEffect::HelperSooner, TEXT("isolde"), TEXT("Drizzle"), TEXT("Steady Rain") },
		{ TEXT("EarlyDusk"), EKind::Helper, EEffect::HelperSooner, TEXT("sable"), TEXT("Nightfall"), TEXT("Early Dusk") },
		{ TEXT("FreshInk"), EKind::Helper, EEffect::HelperSooner, TEXT("odette"), TEXT("SecondDraft"), TEXT("Fresh Ink") },

		{ TEXT("LastToll"), EKind::Boss, EEffect::Toll, TEXT("Bellwether"), nullptr, TEXT("Last Toll") },
		{ TEXT("LanternDust"), EKind::Boss, EEffect::LanternDust, TEXT("MotherLantern"), nullptr, TEXT("Lantern Dust") },

		{ TEXT("DrySummer"), EKind::Reaction, EEffect::WiderReaction, TEXT("Wildfire"), nullptr, TEXT("Dry Summer") },
		{ TEXT("HotSpring"), EKind::Reaction, EEffect::WiderSteam, TEXT("Steam"), nullptr, TEXT("Hot Spring") },
	};
	return Cards;
}

int32 SpecialRules::Find(ESpecialKind Kind, FName Owner)
{
	const TConstArrayView<FSpecialCard> Cards = GetCards();
	for (int32 Index = 0; Index < Cards.Num(); ++Index)
	{
		if (Cards[Index].Kind == Kind && Owner == Cards[Index].Owner) { return Index; }
	}
	return INDEX_NONE;
}

int32 SpecialRules::FindById(FName Id)
{
	const TConstArrayView<FSpecialCard> Cards = GetCards();
	for (int32 Index = 0; Index < Cards.Num(); ++Index)
	{
		if (Id == Cards[Index].Id) { return Index; }
	}
	return INDEX_NONE;
}

TArray<int32> SpecialRules::GetStarting(FName Character, const TArray<FName>& Helpers)
{
	TArray<int32> Cards;
	const int32 Own = Find(ESpecialKind::Signature, Character);
	if (Own != INDEX_NONE) { Cards.Add(Own); }
	for (const FName& Helper : Helpers)
	{
		const int32 Card = Find(ESpecialKind::Helper, Helper);
		if (Card != INDEX_NONE) { Cards.Add(Card); }
	}
	return Cards;
}

void SpecialRules::Apply(int32 Card, FUpgradeFactors& Factors)
{
	const FSpecialCard& Row = GetCards()[Card];
	switch (Row.Effect)
	{
	case ESpecialEffect::Twice:
	case ESpecialEffect::ExtraRing: Factors.TwiceAbility = Row.Ability; break;
	case ESpecialEffect::Sooner:
		Factors.SoonerAbility = Row.Ability;
		Factors.SoonerWait = SoonerWait;
		break;
	case ESpecialEffect::HelperSooner:
	case ESpecialEffect::HelperTwice:
		for (FHelperBoost& Boost : Factors.Helpers)
		{
			if (!Boost.Id.IsNone()) { continue; }
			Boost.Id = Row.Owner;
			if (Row.Effect == ESpecialEffect::HelperSooner) { Boost.Wait = HelperWait; }
			else { Boost.TwiceEvery = HelperTwiceEvery; }
			break;
		}
		break;
	case ESpecialEffect::Toll: Factors.bToll = true; break;
	case ESpecialEffect::LanternDust: Factors.bLanternDust = true; break;
	case ESpecialEffect::WiderReaction: Factors.ReactionReach = ReactionReach; break;
	case ESpecialEffect::WiderSteam: Factors.SteamReach = SteamReach; break;
	}
}

void FBossCardSim::Reset()
{
	*this = FBossCardSim();
}

void FBossCardSim::Step(float DeltaSeconds, bool bToll, bool bDust)
{
	bTolled = false;
	bDusted = false;
	Ring = FMath::Min(Ring + DeltaSeconds, SpecialRules::TollTime);
	if (bToll && (UntilToll -= DeltaSeconds) <= 0.f)
	{
		UntilToll += SpecialRules::TollEvery;
		Ring = 0.f;
		bTolled = true;
	}
	if (bDust && (UntilDust -= DeltaSeconds) <= 0.f)
	{
		UntilDust += SpecialRules::DustEvery;
		bDusted = true;
	}
}
