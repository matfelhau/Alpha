#pragma once

#include "CoreMinimal.h"
#include "../Upgrades/UpgradeSim.h"
#include "WalletSim.generated.h"

/** Prisene og det en runde gir. Tallene er forslag og kan endres fritt. */
namespace ShopRules
{
	/** Uten Danger Level. Med den gir ti minutter 201, omtrent to trekk. */
	inline constexpr int32 StarlightPerMinute = 15;
	inline constexpr int32 BoonPrice = 40;
	inline constexpr int32 EmbersPrice = 100;
	inline constexpr int32 EmbersAmount = 100;
	inline constexpr int32 ShardPrice = 60;
	/** Kortere runder bruker ikke opp en boon. */
	inline constexpr float BoonSeconds = 30.f;
	inline constexpr int32 ExchangeStep = 10;
	inline constexpr int32 MaxAmount = 999999999;
}

enum class EShopItem : uint8 { BoonPower, BoonVitality, Embers, Shard, Count };

struct FShopItem
{
	EShopItem Id = EShopItem::Count;
	int32 Price = 0;
	/** false = vises, men kan ikke kjoepes, fordi det ikke kan brukes til noe ennaa. */
	bool bReady = false;
	/** Kan ikke betales med Starlight som er vekslet fra Moonglass. */
	bool bEarnedOnly = false;
};

/** Det spilleren eier. Navnene paa feltene er lagret paa disk, saa de kan ikke byttes. */
USTRUCT()
struct HORDESPILL_API FWallet
{
	GENERATED_BODY()

	/** Hele saldoen, baade tjent i runder og vekslet. */
	UPROPERTY() int32 Starlight = 0;
	/** Den delen av Starlight som er vekslet fra Moonglass. Kan ikke brukes til trekk eller Shards. */
	UPROPERTY() int32 Exchanged = 0;
	/** Premium. Kan bare veksles til Starlight. */
	UPROPERTY() int32 Moonglass = 0;
	UPROPERTY() int32 Embers = 0;
	UPROPERTY() int32 Shards = 0;
	UPROPERTY() int32 PowerBoons = 0;
	UPROPERTY() int32 VitalityBoons = 0;

	static TConstArrayView<FShopItem> GetItems();
	/** Starlight for en runde paa saa mange sekunder. */
	static int32 GetReward(float Seconds);

	int32 GetOwned(EShopItem Item) const;
	/** Starlight som er tjent i runder. Det eneste som kan brukes til trekk. */
	int32 GetEarned() const { return Starlight - Exchanged; }
	int32 GetSpendable(const FShopItem& Item) const { return Item.bEarnedOnly ? GetEarned() : Starlight; }
	void Earn(int32 Amount);
	bool CanBuy(EShopItem Item) const;
	/** Bruker det vekslede foerst der det er lov, saa det tjente spares til trekk. false uten aa endre noe hvis varen ikke kan kjoepes. */
	bool Buy(EShopItem Item);
	/** Moonglass til Starlight, en til en. false uten aa endre noe hvis det ikke gaar. */
	bool Exchange(int32 Amount);

	/** Kortene neste runde starter med. */
	TArray<EHordeUpgrade> GetBoons() const;
	/** Bruker opp en av hver boon som var med i runden. */
	void SpendBoons(TConstArrayView<EHordeUpgrade> Used);

	/** Oedelagte tall fra disk skal ikke gi minus eller for mye. */
	void Limit();

private:
	int32* FindOwned(EShopItem Item);
};
