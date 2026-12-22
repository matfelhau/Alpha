#pragma once

#include "CoreMinimal.h"

struct FUpgradeFactors;

/** Kort som bare finnes for en figur, en hjelper, en boss eller en reaksjon. De har ingen nivaaer, og tas hoeyst en gang i runden. */
enum class ESpecialKind : uint8
{
	/** Endrer en evne til figuren man spiller. */
	Signature,
	/** Styrker en av hjelperne paa laget. */
	Helper,
	/** Kommer etter at bossen er slaatt. */
	Boss,
	/** Kommer naar elementene til spilleren reagerer med hverandre. */
	Reaction
};

enum class ESpecialEffect : uint8
{
	/** Annenhver gang spilleren bruker evnen, gaar den av en gang til. */
	Twice,
	/** Det samme for Encore, der det bare blir en ring til. */
	ExtraRing,
	/** Annenhver bruk er raskere klar igjen. For evner som bruker opp det de virker paa, eller bare kan vaere i gang en om gangen. */
	Sooner,
	/** Hjelperen er raskere klar igjen. */
	HelperSooner,
	/** Hvert tredje besoek bruker hjelperen evnen to ganger. */
	HelperTwice,
	Toll,
	LanternDust,
	/** Wildfire tar blomster lenger unna. */
	WiderReaction,
	/** Dampskyene blir stoerre. */
	WiderSteam
};

struct FSpecialCard
{
	/** Fast noekkel i lagrede data og flagg. Skal aldri endres. */
	const TCHAR* Id;
	ESpecialKind Kind;
	ESpecialEffect Effect;
	/** Figuren, bossen (Bellwether eller MotherLantern) eller reaksjonen (Wildfire eller Steam) kortet hoerer til. */
	const TCHAR* Owner;
	/** Evnen til figuren eller hjelperen, ellers nullptr. */
	const TCHAR* Ability;
	const TCHAR* Name;
};

/** Alle tallene for kortene. Med vilje smaa: kortene skal gi noe nytt, ikke gjoere runden lett. */
namespace SpecialRules
{
	inline constexpr int32 Stars = 4;
	/** Foerste tilbud et spesialkort kan dukke opp i av seg selv, og sjansen i hvert tilbud etter det. */
	inline constexpr int32 From = 4;
	inline constexpr float Chance = 0.15f;

	/** Hver saa mange gang gaar evnen av en gang til, saa lenge etterpaa, og med denne andelen av skaden. */
	inline constexpr int32 TwiceEvery = 2;
	inline constexpr float TwiceDelay = 0.5f;
	inline constexpr float TwiceDamage = 0.5f;
	/** Ganges med ventetiden etter annenhver bruk. */
	inline constexpr float SoonerWait = 0.75f;

	/** Ganges med ventetiden til hjelperen. */
	inline constexpr float HelperWait = 0.8f;
	inline constexpr int32 HelperTwiceEvery = 3;

	inline constexpr float ReactionReach = 1.4f;
	/** Mindre enn over, for her vokser flaten som skader. */
	inline constexpr float SteamReach = 1.25f;

	/** Klokken til The Bellwether: en ring ut fra spilleren. Dytter mer enn den skader. */
	inline constexpr float TollEvery = 12.f;
	inline constexpr float TollTime = 0.6f;
	inline constexpr float TollRadius = 450.f;
	inline constexpr float TollDamage = 3.f;
	inline constexpr float TollKnockback = 500.f;

	/** Lyset til Mother Lantern. */
	inline constexpr float DustRadius = 210.f;
	inline constexpr float DustEvery = 1.f;
	inline constexpr float DustDamage = 1.5f;

	HORDESPILL_API TConstArrayView<FSpecialCard> GetCards();
	/** Plassen i GetCards, eller INDEX_NONE. */
	HORDESPILL_API int32 Find(ESpecialKind Kind, FName Owner);
	HORDESPILL_API int32 FindById(FName Id);
	/** Kortene som kan komme i en runde med figuren og hjelperne. Bosser og reaksjoner kommer til underveis. */
	HORDESPILL_API TArray<int32> GetStarting(FName Character, const TArray<FName>& Helpers);
	/** Lar kortet virke. */
	HORDESPILL_API void Apply(int32 Card, FUpgradeFactors& Factors);
}

/** Klokken og lyset fra bosskortene. Ren C++, saa de kan testes alene. */
class HORDESPILL_API FBossCardSim
{
public:
	void Reset();
	/** bToll og bDust er kortene spilleren har. */
	void Step(float DeltaSeconds, bool bToll, bool bDust);
	/** Sant bare i ruten ringen begynner. */
	bool HasTolled() const { return bTolled; }
	bool IsRinging() const { return Ring < SpecialRules::TollTime; }
	/** 0 til 1 mens ringen gaar utover. */
	float GetRing() const { return FMath::Clamp(Ring / SpecialRules::TollTime, 0.f, 1.f); }
	/** Sant i ruten lyset skader. */
	bool HasDusted() const { return bDusted; }

private:
	float UntilToll = SpecialRules::TollEvery;
	float UntilDust = SpecialRules::DustEvery;
	/** Sekunder siden klokken slo. */
	float Ring = SpecialRules::TollTime;
	bool bTolled = false;
	bool bDusted = false;
};
