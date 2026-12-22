#include "WalletSim.h"

namespace
{
	void AddTo(int32& Value, int32 Amount)
	{
		Value = static_cast<int32>(FMath::Clamp(static_cast<int64>(Value) + Amount, static_cast<int64>(0), static_cast<int64>(ShopRules::MaxAmount)));
	}

	const FShopItem* Find(EShopItem Item)
	{
		for (const FShopItem& Entry : FWallet::GetItems()) { if (Entry.Id == Item) { return &Entry; } }
		return nullptr;
	}

	int32 GetAmount(EShopItem Item) { return Item == EShopItem::Embers ? ShopRules::EmbersAmount : 1; }
}

TConstArrayView<FShopItem> FWallet::GetItems()
{
	static const FShopItem Items[] =
	{
		{ EShopItem::BoonPower, ShopRules::BoonPrice, true },
		{ EShopItem::BoonVitality, ShopRules::BoonPrice, true },
		{ EShopItem::Embers, ShopRules::EmbersPrice, true },
		{ EShopItem::Shard, ShopRules::ShardPrice, true, true },
	};
	return Items;
}

int32 FWallet::GetReward(float Seconds)
{
	// Tillegget hindrer at en avrunding rett under et helt tall koster 1 Starlight.
	return Seconds > 0.f ? FMath::FloorToInt32(FMath::Min(Seconds, 86400.f) * ShopRules::StarlightPerMinute / 60.f + 0.01f) : 0;
}

int32* FWallet::FindOwned(EShopItem Item)
{
	switch (Item)
	{
	case EShopItem::BoonPower: return &PowerBoons;
	case EShopItem::BoonVitality: return &VitalityBoons;
	case EShopItem::Embers: return &Embers;
	case EShopItem::Shard: return &Shards;
	default: return nullptr;
	}
}

int32 FWallet::GetOwned(EShopItem Item) const
{
	const int32* Owned = const_cast<FWallet*>(this)->FindOwned(Item);
	return Owned ? *Owned : 0;
}

void FWallet::Earn(int32 Amount)
{
	if (Amount > 0) { AddTo(Starlight, Amount); }
}

bool FWallet::CanBuy(EShopItem Item) const
{
	const FShopItem* Found = Find(Item);
	return Found && Found->bReady && GetSpendable(*Found) >= Found->Price && GetOwned(Item) <= ShopRules::MaxAmount - GetAmount(Item);
}

bool FWallet::Buy(EShopItem Item)
{
	if (!CanBuy(Item)) { return false; }
	const FShopItem& Found = *Find(Item);
	Starlight -= Found.Price;
	if (!Found.bEarnedOnly) { Exchanged = FMath::Max(0, Exchanged - Found.Price); }
	AddTo(*FindOwned(Item), GetAmount(Item));
	return true;
}

bool FWallet::Exchange(int32 Amount)
{
	if (Amount <= 0 || Amount > Moonglass || Starlight > ShopRules::MaxAmount - Amount) { return false; }
	Moonglass -= Amount;
	Starlight += Amount;
	Exchanged += Amount;
	return true;
}

TArray<EHordeUpgrade> FWallet::GetBoons() const
{
	TArray<EHordeUpgrade> Boons;
	if (PowerBoons > 0) { Boons.Add(EHordeUpgrade::Power); }
	if (VitalityBoons > 0) { Boons.Add(EHordeUpgrade::Vitality); }
	return Boons;
}

void FWallet::SpendBoons(TConstArrayView<EHordeUpgrade> Used)
{
	if (Used.Contains(EHordeUpgrade::Power)) { AddTo(PowerBoons, -1); }
	if (Used.Contains(EHordeUpgrade::Vitality)) { AddTo(VitalityBoons, -1); }
}

void FWallet::Limit()
{
	for (int32* Value : { &Starlight, &Moonglass, &Embers, &Shards, &PowerBoons, &VitalityBoons }) { *Value = FMath::Clamp(*Value, 0, ShopRules::MaxAmount); }
	Exchanged = FMath::Clamp(Exchanged, 0, Starlight);
}
