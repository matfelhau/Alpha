#pragma once

#include "CoreMinimal.h"
#include "CardSets.h"
#include "Math/RandomStream.h"
#include "SpecialCards.h"

/** Kortene man velger mellom ved nytt nivaa. Nye kort: legg til her, i UpgradeSim.cpp og i GameText.h. */
enum class EHordeUpgrade : uint8
{
	Power,
	Tempo,
	Reach,
	Swift,
	Magnet,
	Vitality,
	/** Styrker effekten til elementet spilleren har. Navn og tekst foelger elementet. */
	Potency,
	/** Fyller paa liv. Kommer bare naar det er for faa andre kort igjen, og kan alltid tas. */
	Mend,
	Count
};

/** Et kort i tilbudet. Flere stjerner gir flere nivaaer paa en gang. */
struct FUpgradeOffer
{
	EHordeUpgrade Card = EHordeUpgrade::Power;
	/** 3 til 5. */
	int32 Stars = 3;
	/** Element nummer to, som tallet i listen til SetElements. INDEX_NONE for alle andre kort, og da gjelder Card. */
	int32 Element = INDEX_NONE;
	bool IsElement() const { return Element != INDEX_NONE; }
	/** Fusion av Card og vaapenet. Gir ingen nivaaer, og har alltid 5 stjerner. */
	bool bFusion = false;
	/** Plassen i SpecialRules::GetCards. Slike kort gir ingen nivaaer. INDEX_NONE for alle andre, og da gjelder Card. */
	int32 Special = INDEX_NONE;
	bool IsSpecial() const { return Special != INDEX_NONE; }
	/** 3 stjerner gir ett nivaa, 4 gir to og 5 gir tre. */
	int32 GetLevels() const { return bFusion || IsSpecial() ? 0 : Stars - 2; }
	bool operator==(const FUpgradeOffer& Other) const { return Card == Other.Card && Stars == Other.Stars && Element == Other.Element && bFusion == Other.bFusion && Special == Other.Special; }
};

/** Det et Helper-kort gir en av hjelperne. */
struct FHelperBoost
{
	/** Figuren. Tom = ledig plass. */
	FName Id;
	/** Ganges med ventetiden. */
	float Wait = 1.f;
	/** Hver saa mange besoek bruker hun evnen to ganger. 0 = aldri. */
	int32 TwiceEvery = 0;
};

/** Det alle nivaaene gir til sammen. Faktorer er 1 uten kort. */
struct FUpgradeFactors
{
	float Damage = 1.f;
	float AttackSpeed = 1.f;
	float Area = 1.f;
	float MoveSpeed = 1.f;
	float PickupRadius = 1.f;
	float MaxHealth = 1.f;
	float EffectStrength = 1.f;
	/** Kommer fra figuren. 0 = aldri kritisk. */
	float CritChance = 0.f;
	float CritDamage = 1.5f;

	// Spesialkortene. Tallene bak staar i SpecialRules.
	/** Annenhver gang spilleren bruker denne evnen, gaar den av en gang til. Tom = ingen. */
	FName TwiceAbility;
	/** Annenhver bruk av denne er raskere klar igjen. Tom = ingen. */
	FName SoonerAbility;
	/** Ganges med ventetiden de gangene. */
	float SoonerWait = 1.f;
	FHelperBoost Helpers[2];
	/** Ganges med hvor langt Wildfire tar blomster, og med hvor store dampskyene er. */
	float ReactionReach = 1.f;
	float SteamReach = 1.f;
	bool bToll = false;
	bool bLanternDust = false;
};

/** Alle tallene for kortene. Oekningen legges til for hvert nivaa: tre Power gir 1 + 3 * 0,2. */
namespace UpgradeRules
{
	inline constexpr int32 CardsPerOffer = 3;
	inline constexpr int32 MaxLevel = 5;
	inline constexpr float Power = 0.20f;
	inline constexpr float Tempo = 0.12f;
	inline constexpr float Reach = 0.15f;
	inline constexpr float Swift = 0.08f;
	inline constexpr float Magnet = 0.30f;
	inline constexpr float Vitality = 0.20f;
	inline constexpr float Potency = 0.25f;
	/** Andel av fullt liv, per nivaa kortet gir. */
	inline constexpr float Mend = 0.30f;
	/** Tallet over for dette kortet. */
	HORDESPILL_API float GetPerLevel(EHordeUpgrade Card);
	/** Det saa mange nivaaer gir til sammen, i hele prosent. */
	HORDESPILL_API int32 GetPercent(EHordeUpgrade Card, int32 Levels);
	/** Evnen kortet hjelper mest, av dem figuren har. NAME_None naar ingen skiller seg ut. */
	HORDESPILL_API FName GetGoodWith(EHordeUpgrade Card, const TArray<FName>& Abilities);

	/** Saa mange ganger per runde. */
	inline constexpr int32 Rerolls = 2;
	inline constexpr int32 Banishes = 1;
	inline constexpr int32 Holds = 1;

	/** Sjansene gjelder hvert kort. Resten er 3 stjerner. */
	inline constexpr float FourStars = 0.20f;
	inline constexpr float FiveStars = 0.05f;
	/** Legges til FiveStars for hvert tilbud paa rad uten 5 stjerner. */
	inline constexpr float FiveStarsGrowth = 0.01f;
	/** Senest dette tilbudet har et kort med 5 stjerner. */
	inline constexpr int32 FiveStarsBy = 10;

	/** Tilbudet der kortet med element nummer to kommer foerst, og hvor mange det er til neste naar det ikke ble tatt. */
	inline constexpr int32 ElementFrom = 5;
	inline constexpr int32 ElementEvery = 3;
}

/** Nivaaene paa kortene og koeen av valg i en runde. Ren C++, saa den kan testes alene. */
class HORDESPILL_API FUpgradeSim
{
public:
	/** Eget froe per runde. Toemmer nivaaer, koe og tilbud. */
	void Reset(int32 Seed);
	/** Hvor mange elementer det kan velges mellom som nummer to. Ett kan tas i hver runde. Kalles etter Reset. */
	void SetElements(int32 Count) { NumElements = Count; }
	bool HasSecondElement() const { return bElementTaken; }
	/** Naar Needs er paa topp, kommer Fusion foerst i hvert tilbud, eller i en kiste, til den er tatt. Kalles etter Reset. */
	void SetFusion(EHordeUpgrade Needs) { FusionNeeds = Needs; }
	bool IsFused() const { return bFused; }
	/** Et spesialkort kan komme i resten av runden. bNow = i det neste tilbudet det er plass i. Tas hoeyst en gang. */
	void AddSpecial(int32 Card, bool bNow = false);
	const TArray<int32>& GetSpecials() const { return Specials; }
	/** Kortet er ikke med i bunken, og kommer aldri i runden. Kalles etter Reset. Koster ikke et Banish. */
	void LeaveOut(EHordeUpgrade Card) { Banished[static_cast<int32>(Card)] = true; }
	/** Nivaaer utenom valgene, bare til proevekjoeringer og tester. */
	void Give(EHordeUpgrade Card, int32 Levels);
	/** Hele tallet fra FExpProgress::Add. Hvert nivaa gir ett valg. */
	void AddLevels(int32 Levels);
	/** Forkaster valgene som venter, men beholder nivaaene, f.eks. naar spilleren doer. */
	void DropChoices();

	/** Runden skal staa stille saa lenge dette er sant. */
	bool IsChoosing() const { return Offer.Num() > 0; }
	/** Ulike kort, hoeyst CardsPerOffer. */
	const TArray<FUpgradeOffer>& GetOffer() const { return Offer; }
	/** Valg som gjenstaar, medregnet det som vises. */
	int32 GetWaiting() const { return Waiting; }
	/** Tar kortet og legger fram neste tilbud. false hvis plassen er tom. */
	bool Choose(int32 Index, FUpgradeOffer& OutTaken);
	/** Nye kort i det samme valget. Saa langt det gaar, ingen av dem som laa der. false naar det ikke gaar. */
	bool Reroll();
	/** Tar kortet ut av resten av runden, og legger et nytt paa plassen. Ikke Mend og Fusion. */
	bool Banish(int32 Index);
	/** Sparer kortet til neste nivaa, med de samme stjernene. Valget naa gjenstaar. Ikke Mend og Fusion. */
	bool Hold(int32 Index);
	int32 GetRerolls() const { return RerollsLeft; }
	int32 GetBanishes() const { return BanishesLeft; }
	int32 GetHolds() const { return HoldsLeft; }
	/** Kortet som er spart til neste nivaa. Count = ingen. */
	EHordeUpgrade GetHeld() const { return bHolding ? Held.Card : EHordeUpgrade::Count; }
	/** Vanlige kort med nivaaer kan fjernes og spares. */
	static bool IsLeveled(const FUpgradeOffer& Entry) { return !Entry.bFusion && !Entry.IsElement() && !Entry.IsSpecial() && GetMaxLevel(Entry.Card) > 0; }
	/** Count tilfeldige kort utenom valgene, med de samme sjansene for stjerner. Ulike kort saa langt det gaar. Er alt paa topp, blir det Mend. */
	TArray<FUpgradeOffer> GrantRandom(int32 Count, float FourStars = UpgradeRules::FourStars, float FiveStars = UpgradeRules::FiveStars);

	/** Et nivaa utenom valgene, f.eks. fra shoppen. false paa hoeyeste nivaa. */
	bool Grant(EHordeUpgrade Card);

	int32 GetTaken(EHordeUpgrade Card) const { return Taken[static_cast<int32>(Card)]; }
	/** 0 = uten tak. */
	static int32 GetMaxLevel(EHordeUpgrade Card) { return Card == EHordeUpgrade::Mend ? 0 : UpgradeRules::MaxLevel; }
	/** Kortene og settene samlet. */
	FUpgradeFactors GetFactors() const;
	const FCardSets& GetSets() const { return Sets; }

private:
	/** Replaced er tilbudet som byttes ut med Reroll: de kortene skal helst ikke komme igjen, men Fusion, elementet og spesialkortet blir liggende. */
	void DrawOffer(const TArray<FUpgradeOffer>& Replaced = {});
	/** Stjernene til kortene fra First og ut. De foer har alt sine. */
	void DrawStars(int32 First);
	bool IsElementReady() const;
	bool IsFusionReady() const;
	/** Legger et spesialkort i tilbudet, hvis det er tur til det. */
	void DrawSpecial();
	FUpgradeOffer MakeFusion() const;
	/** Kortene som ikke er paa topp. Uten Mend. */
	TArray<EHordeUpgrade> GetDeck() const;
	/** Terningkastet for ett kort. Five og Four er sjansene for 5 og 4 stjerner. */
	int32 RollStars(EHordeUpgrade Card, float Five, float Four = UpgradeRules::FourStars);
	/** Et kort faar aldri flere stjerner enn det er nivaaer igjen til. */
	int32 GetMaxStars(EHordeUpgrade Card) const;

	int32 Taken[static_cast<int32>(EHordeUpgrade::Count)] = {};
	FCardSets Sets;
	TArray<FUpgradeOffer> Offer;
	FRandomStream Random;
	int32 Waiting = 0;
	/** Tilbud paa rad uten 5 stjerner. */
	int32 WithoutFive = 0;
	int32 NumElements = 0;
	/** Tilbud som er lagt fram i runden. */
	int32 NumOffers = 0;
	bool bElementTaken = false;
	/** Count = ingen Fusion med dette vaapenet. */
	EHordeUpgrade FusionNeeds = EHordeUpgrade::Count;
	bool bFused = false;
	/** Spesialkortene spilleren har tatt, de som kan komme, og de som skal komme foerst. */
	TArray<int32> Specials;
	TArray<int32> SpecialDeck;
	TArray<int32> SpecialDue;
	bool Banished[static_cast<int32>(EHordeUpgrade::Count)] = {};
	FUpgradeOffer Held;
	bool bHolding = false;
	int32 RerollsLeft = UpgradeRules::Rerolls;
	int32 BanishesLeft = UpgradeRules::Banishes;
	int32 HoldsLeft = UpgradeRules::Holds;
};
