#include "CardPlanStore.h"

UCardPlanStore& UCardPlanStore::Get()
{
	return *GetMutableDefault<UCardPlanStore>();
}

void UCardPlanStore::PostInitProperties()
{
	Super::PostInitProperties();
	Plan.Read(Order, Favourites);
	Deck.Read(DeckOut);
}

void UCardPlanStore::SetPlan(const FCardPlan& NewPlan)
{
	Plan = NewPlan;
	Order = Plan.WriteOrder();
	Favourites = Plan.WriteFavourites();
	SaveConfig();
}

void UCardPlanStore::SetDeck(const FCardDeck& NewDeck)
{
	Deck = NewDeck;
	DeckOut = Deck.Write();
	SaveConfig();
}

void UCardPlanStore::SetAutoPick(bool bOn)
{
	bAutoPick = bOn;
	SaveConfig();
}
