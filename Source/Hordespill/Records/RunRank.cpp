#include "RunRank.h"

#include "../GameText.h"
#include "../HordeRoster.h"
#include "../Upgrades/UpgradeSim.h"
#include "CardList.h"
#include "RecordBook.h"
#include "StatBook.h"

namespace
{
	/** Kort med faerre nivaaer til sammen har ikke rukket aa bli en stil. */
	constexpr int32 MinLevels = 3;

	static_assert(UE_ARRAY_COUNT(GameText::Run::First) == static_cast<int32>(EHordeElement::Ink) + 1);
	static_assert(UE_ARRAY_COUNT(GameText::Run::Last) == static_cast<int32>(EHordeUpgrade::Mend) && UE_ARRAY_COUNT(GameText::Run::Traits) == static_cast<int32>(EHordeUpgrade::Mend));

	/** Kortene med hoeyest nivaa foerst. Like nivaaer staar i fast rekkefoelge. */
	TArray<EHordeUpgrade> GetBest(const FPastRun& Run)
	{
		const EHordeElement Element = RecordRules::GetElement(Run.Element);
		// Kortet til elementet sier mest om runden, saa det vinner naar det er likt.
		const EHordeUpgrade Order[] = { EHordeUpgrade::Potency, EHordeUpgrade::Tempo, EHordeUpgrade::Power, EHordeUpgrade::Reach, EHordeUpgrade::Swift, EHordeUpgrade::Vitality, EHordeUpgrade::Magnet };
		TArray<TPair<int32, EHordeUpgrade>> Taken;
		int32 Sum = 0;
		for (const EHordeUpgrade Card : Order)
		{
			const int32 Level = Run.GetLevel(CardList::GetKey(Card, Element));
			Sum += Level;
			if (Level > 0) { Taken.Emplace(Level, Card); }
		}
		Taken.StableSort([](const TPair<int32, EHordeUpgrade>& One, const TPair<int32, EHordeUpgrade>& Other) { return One.Key > Other.Key; });
		TArray<EHordeUpgrade> Best;
		for (const TPair<int32, EHordeUpgrade>& Entry : Taken) { if (Sum >= MinLevels) { Best.Add(Entry.Value); } }
		return Best;
	}

	const FCardId* GetFusion(const FPastRun& Run)
	{
		return CardList::All().FindByPredicate([&Run](const FCardId& Id) { return Id.Type == ECardType::Fusion && Run.Cards.ContainsByPredicate([&Id](const FPastCard& Card) { return Card.Key == CardList::GetKey(Id); }); });
	}

	ERunRank Grade(float Value, const float (&Limits)[3], bool bLowest)
	{
		int32 Passed = 0;
		for (const float Limit : Limits) { Passed += (bLowest ? Value <= Limit : Value >= Limit) ? 1 : 0; }
		return static_cast<ERunRank>(Passed);
	}
}

float RunRank::GetHitsPerMinute(const FPastRun& Run)
{
	return Run.Hits / FMath::Max(1.f, Run.Seconds / 60.f);
}

FRunRanks RunRank::Get(const FPastRun& Run)
{
	FRunRanks Ranks;
	Ranks.Time = Grade(Run.Seconds, Seconds, false);
	Ranks.Kills = Grade(static_cast<float>(Run.Kills), Kills, false);
	Ranks.Hits = Grade(GetHitsPerMinute(Run), HitsPerMinute, true);
	const int32 Sum = static_cast<int32>(Ranks.Time) + static_cast<int32>(Ranks.Kills) + static_cast<int32>(Ranks.Hits);
	// En kort runde uten treff skal ikke gi en god karakter.
	Ranks.Total = static_cast<ERunRank>(FMath::Min(FMath::RoundToInt32(Sum / 3.f), static_cast<int32>(Ranks.Time) + 1));
	return Ranks;
}

const TCHAR* RunRank::GetLetter(ERunRank Rank)
{
	switch (Rank)
	{
	case ERunRank::S: return TEXT("S");
	case ERunRank::A: return TEXT("A");
	case ERunRank::B: return TEXT("B");
	default: return TEXT("C");
	}
}

FString RunRank::GetName(const FPastRun& Run)
{
	if (const FCardId* Fusion = GetFusion(Run))
	{
		switch (Fusion->Fusion)
		{
		case EHordeFusion::Daybreak: return GameText::Daybreak;
		case EHordeFusion::WallOfSound: return GameText::WallOfSound;
		case EHordeFusion::Noon: return GameText::Noon;
		case EHordeFusion::Solo: return GameText::Solo;
		case EHordeFusion::HarvestMoon: return GameText::HarvestMoon;
		default: return GameText::WildGarden;
		}
	}
	const TArray<EHordeUpgrade> Best = GetBest(Run);
	if (Best.Num() == 0) { return GameText::Run::FreshStart; }
	// Er elementet sterkest, sier det neste kortet hva slags runde det var.
	const EHordeUpgrade Style = Best[0] == EHordeUpgrade::Potency && Best.Num() > 1 ? Best[1] : Best[0];
	return FString::Printf(TEXT("%s %s"), GameText::Run::First[static_cast<int32>(RecordRules::GetElement(Run.Element))], GameText::Run::Last[static_cast<int32>(Style)]);
}

FString RunRank::GetText(const FPastRun& Run)
{
	const TArray<EHordeUpgrade> Best = GetBest(Run);
	if (Best.Num() == 0) { return GameText::Run::FreshStartText; }
	FString One = GameText::Run::Traits[static_cast<int32>(Best[0])];
	One[0] = FChar::ToUpper(One[0]);
	return Best.Num() == 1 ? One + TEXT(".") : GameText::Run::With(One, GameText::Run::Traits[static_cast<int32>(Best[1])]);
}
