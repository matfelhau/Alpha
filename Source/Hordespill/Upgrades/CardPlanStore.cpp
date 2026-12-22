#include "CardPlanStore.h"

UCardPlanStore& UCardPlanStore::Get()
{
	return *GetMutableDefault<UCardPlanStore>();
}

void UCardPlanStore::PostInitProperties()
{
	Super::PostInitProperties();
	Plan.Read(Order, Favourites);
}

void UCardPlanStore::SetPlan(const FCardPlan& NewPlan)
{
	Plan = NewPlan;
	Order = Plan.WriteOrder();
	Favourites = Plan.WriteFavourites();
	SaveConfig();
}

void UCardPlanStore::SetAutoPick(bool bOn)
{
	bAutoPick = bOn;
	SaveConfig();
}
