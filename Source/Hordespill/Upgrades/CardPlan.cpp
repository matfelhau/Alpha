#include "CardPlan.h"

namespace
{
	/** Navnene i filen. Skal aldri endres. */
	const TCHAR* const Names[] = { TEXT("Power"), TEXT("Tempo"), TEXT("Reach"), TEXT("Swift"), TEXT("Magnet"), TEXT("Vitality"), TEXT("Potency") };
	static_assert(UE_ARRAY_COUNT(Names) == FCardPlan::Num, "Et navn per kort med nivaaer");
}

const TCHAR* FCardPlan::GetKey(EHordeUpgrade Card)
{
	return Names[static_cast<int32>(Card)];
}

FCardPlan::FCardPlan()
{
	Read(FString(), FString());
}

void FCardPlan::Move(int32 From, int32 To)
{
	if (!Order.IsValidIndex(From) || !Order.IsValidIndex(To) || From == To) { return; }
	const EHordeUpgrade Card = Order[From];
	Order.RemoveAt(From);
	Order.Insert(Card, To);
}

bool FCardPlan::ToggleFavourite(EHordeUpgrade Card)
{
	if (Favourites.Remove(Card) > 0) { return true; }
	if (Favourites.Num() >= MaxFavourites || static_cast<int32>(Card) >= Num) { return false; }
	Favourites.Add(Card);
	return true;
}

int32 FCardPlan::Pick(const TArray<FUpgradeOffer>& Offer) const
{
	int32 Best = 0;
	int32 BestPlace = MAX_int32;
	for (int32 Index = 0; Index < Offer.Num(); ++Index)
	{
		if (Offer[Index].bFusion) { return Index; }
		// Et nytt element eller et spesialkort kommer sjelden, og gaar foran listen.
		const bool bRare = Offer[Index].IsElement() || Offer[Index].IsSpecial();
		const int32 Place = bRare ? -1 : Order.Find(Offer[Index].Card);
		if ((Place != INDEX_NONE || bRare) && Place < BestPlace)
		{
			Best = Index;
			BestPlace = Place;
		}
	}
	return Best;
}

FString FCardPlan::Write(const TArray<EHordeUpgrade>& Cards)
{
	FString Line;
	for (const EHordeUpgrade Card : Cards)
	{
		if (!Line.IsEmpty()) { Line += TEXT(","); }
		Line += Names[static_cast<int32>(Card)];
	}
	return Line;
}

TArray<EHordeUpgrade> FCardPlan::Parse(const FString& Line)
{
	TArray<FString> Parts;
	Line.ParseIntoArray(Parts, TEXT(","));
	TArray<EHordeUpgrade> Cards;
	for (const FString& Part : Parts)
	{
		for (int32 Index = 0; Index < Num; ++Index)
		{
			if (Part == Names[Index]) { Cards.AddUnique(static_cast<EHordeUpgrade>(Index)); }
		}
	}
	return Cards;
}

void FCardPlan::Read(const FString& InOrder, const FString& InFavourites)
{
	Order = Parse(InOrder);
	for (int32 Index = 0; Index < Num; ++Index) { Order.AddUnique(static_cast<EHordeUpgrade>(Index)); }
	Favourites = Parse(InFavourites);
	if (Favourites.Num() > MaxFavourites) { Favourites.SetNum(MaxFavourites); }
}
