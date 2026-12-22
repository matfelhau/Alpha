#include "ShopFlyt.h"

#include "WalletSim.h"

void FShopFlyt::MoveTab(int32 Step)
{
	constexpr int32 Count = static_cast<int32>(EShopTab::Moonglass) + 1;
	if (Step != 0) { ShowTab(static_cast<EShopTab>((static_cast<int32>(Tab) + (Step > 0 ? 1 : -1) + Count) % Count)); }
}

void FShopFlyt::ShowTab(EShopTab NewTab)
{
	if (Tab == NewTab) { return; }
	Tab = NewTab;
	Marked = 0;
	Yaw = 0.f;
}

int32 FShopFlyt::GetCount() const
{
	return Tab == EShopTab::Supplies ? FWallet::GetItems().Num() : Tab == EShopTab::Weapons ? NumWeapons : 0;
}

void FShopFlyt::Move(int32 Step)
{
	const int32 Count = GetCount();
	if (Step != 0 && Count > 0) { Mark((Marked + (Step > 0 ? 1 : -1) + Count) % Count); }
}

void FShopFlyt::Mark(int32 Index)
{
	if (Index < 0 || Index >= GetCount() || Index == Marked) { return; }
	Marked = Index;
	Yaw = 0.f;
}

void FShopFlyt::MoveExchange(int32 Step, int32 Moonglass)
{
	if (Step == 0) { return; }
	Wanted = FMath::Clamp(GetExchange(Moonglass) + (Step > 0 ? 1 : -1) * ShopRules::ExchangeStep, 0, Moonglass);
}

void FShopFlyt::SetExchangePercent(int32 Percent, int32 Moonglass)
{
	const double Share = static_cast<double>(Moonglass) * FMath::Clamp(Percent, 0, 100) / 100.0;
	// Hele steg, men helt til hoeyre er alltid alt.
	Wanted = Percent >= 100 ? Moonglass : FMath::RoundToInt32(Share / ShopRules::ExchangeStep) * ShopRules::ExchangeStep;
}
