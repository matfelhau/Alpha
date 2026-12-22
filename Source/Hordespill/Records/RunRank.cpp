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

	EHordeElement GetElement(const FPastRun& Run)
	{
		for (int32 Index = 0; Index <= static_cast<int32>(EHordeElement::Ink); ++Index)
		{
			if (RecordRules::GetKey(static_cast<EHordeElement>(Index)) == Run.Element) { return static_cast<EHordeElement>(Index); }
		}
		return EHordeElement::Fire;
	}

	/** Kortene med hoeyest nivaa foerst. Like nivaaer staar i fast rekkefoelge. */
	TArray<EHordeUpgrade> GetBest(const FPastRun& Run)
	{
		const EHordeElement Element = GetElement(Run);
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

FRunRanks RunRank::Get(const FPastRun& Run)
{
	FRunRanks Ranks;
	Ranks.Time = Grade(Run.Seconds, Seconds, false);
	Ranks.Kills = Grade(static_cast<float>(Run.Kills), Kills, false);
	Ranks.Hits = Grade(Run.Hits / FMath::Max(1.f, Run.Seconds / 60.f), HitsPerMinute, true);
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
		default: return GameText::WildGarden;
		}
	}
	const TArray<EHordeUpgrade> Best = GetBest(Run);
	if (Best.Num() == 0) { return GameText::Run::FreshStart; }
	// Er elementet sterkest, sier det neste kortet hva slags runde det var.
	const EHordeUpgrade Style = Best[0] == EHordeUpgrade::Potency && Best.Num() > 1 ? Best[1] : Best[0];
	return FString::Printf(TEXT("%s %s"), GameText::Run::GetFirst(GetElement(Run)), GameText::Run::GetLast(Style));
}

FString RunRank::GetText(const FPastRun& Run)
{
	const TArray<EHordeUpgrade> Best = GetBest(Run);
	if (Best.Num() == 0) { return GameText::Run::FreshStartText; }
	const EHordeElement Element = GetElement(Run);
	return Best.Num() == 1 ? FString::Printf(TEXT("%s."), GameText::Run::GetHow(Best[0])) : FString::Printf(TEXT("%s, %s."), GameText::Run::GetHow(Best[0]), GameText::Run::GetWith(Best[1], Element));
}
