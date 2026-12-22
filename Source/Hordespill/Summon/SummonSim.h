#pragma once

#include "CoreMinimal.h"
#include "../Shop/WalletSim.h"
#include "Math/RandomStream.h"
#include "SummonSim.generated.h"

/** Sjansene er godkjent av Mathias 2026-12-22. De skal ogsaa staa paa skjermen, og leses da herfra. */
namespace SummonRules
{
	/** Starlight per trekk. */
	inline constexpr int32 Price = 100;
	/** Gratis trekk etter den foerste runden, bare for karakterer. */
	inline constexpr int32 WelcomePulls = 10;
	/** 4 stjerner eller bedre kommer senest paa dette trekket. */
	inline constexpr int32 FourBy = 10;
	inline constexpr int32 ChosenWeaponShards = 20;

	inline constexpr float CharacterFive = 0.03f;
	inline constexpr float CharacterFour = 0.12f;
	inline constexpr int32 CharacterFiveBy = 40;

	inline constexpr float WeaponFive = 0.04f;
	inline constexpr float WeaponFour = 0.16f;
	inline constexpr int32 WeaponFiveBy = 30;

	// Forslag, ikke bestemt.
	/** Resten av trekkene er Shards: 35 % for karakterer og 40 % for vaapen. */
	inline constexpr float CharacterBoon = 0.5f;
	inline constexpr float WeaponBoon = 0.4f;
	inline constexpr int32 ShardsPerPrize = 1;
	/** Den foerste og tre til. For et vaapen er hver kopi etter den foerste et steg med Temper. */
	inline constexpr int32 MaxCopies = 4;
	/** Shards for ett steg med Temper, og hvor mye skade det gir. */
	inline constexpr int32 TemperShards = 10;
	inline constexpr float TemperDamage = 0.05f;
	/** Saving For regner med runder paa saa mange minutter. */
	inline constexpr int32 RunMinutes = 10;
	/** I stedet for en kopi som ikke lenger gir noe. */
	inline constexpr int32 ShardsForSpareFive = 20;
	inline constexpr int32 ShardsForSpareFour = 5;
	/** Saa mange av de siste trekkene kan spilleren se. */
	inline constexpr int32 MaxHistory = 20;

	/** Trekk mellom hver med 5 stjerner i snitt, naar garantien er regnet med. */
	inline float GetAverage(float Chance, int32 By) { return (1.f - FMath::Pow(1.f - Chance, static_cast<float>(By))) / Chance; }
}

enum class ESummonBanner : uint8 { Characters, Weapons };
/** Tallene er lagret paa disk. Nye kommer sist. */
UENUM()
enum class ESummonPrize : uint8 { Character, Weapon, Boon, Shards };

/** Det man kan trekke. */
struct HORDESPILL_API FSummonPool
{
	/** 5 stjerner. Startfiguren er ikke med. */
	TArray<FName> Characters;
	/** 5 stjerner. */
	TArray<FName> Signatures;
	TArray<FName> FourStars;

	/** Bare figurer som er ferdige, og vaapnene i listen. */
	static FSummonPool FromRoster(const class UHordeRoster& Roster);
	/** Det spilleren kan gaa for. */
	const TArray<FName>& GetTargets(ESummonBanner Banner) const { return Banner == ESummonBanner::Characters ? Characters : Signatures; }
	bool CanDraw(ESummonBanner Banner, FName Target) const { return FourStars.Num() > 0 && GetTargets(Banner).Contains(Target); }
};

USTRUCT()
struct FSummonResult
{
	GENERATED_BODY()

	UPROPERTY() ESummonPrize Prize = ESummonPrize::Shards;
	/** 3 til 5. */
	UPROPERTY() int32 Stars = 3;
	/** Figuren eller vaapenet. */
	UPROPERTY() FName Id;
	/** Bare Vitality eller Power. */
	UPROPERTY() bool bVitality = false;
	/** Shards, ogsaa for en kopi for mye. */
	UPROPERTY() int32 Shards = 0;
	UPROPERTY() bool bNew = false;
};

/** Hvor langt det er til den spilleren sparer til, helt sikkert. Den kan komme foer. */
struct FSummonSaving
{
	FName Target;
	int32 Starlight = 0;
	/** Starlight for alle trekkene fram til garantien. */
	int32 Goal = 0;
	int32 Runs = 0;
};

/** Det spilleren har trukket, og hvor langt det er til garantiene. Navnene paa feltene er lagret paa disk, saa de kan ikke byttes. */
USTRUCT()
struct HORDESPILL_API FSummonBook
{
	GENERATED_BODY()

	/** Antall av hver figur og hvert vaapen. */
	UPROPERTY() TMap<FName, int32> Characters;
	UPROPERTY() TMap<FName, int32> Weapons;
	/** Trekk paa rad uten 5 stjerner, og uten 4 eller bedre. */
	UPROPERTY() int32 CharactersWithoutFive = 0;
	UPROPERTY() int32 CharactersWithoutFour = 0;
	UPROPERTY() int32 WeaponsWithoutFive = 0;
	UPROPERTY() int32 WeaponsWithoutFour = 0;
	/** Det spilleren gaar for. */
	UPROPERTY() FName ChosenCharacter;
	UPROPERTY() FName ChosenWeapon;
	/** Det sist valgte var et vaapen, saa det er det spilleren sparer til. */
	UPROPERTY() bool bSavingForWeapon = false;
	/** Nyeste foerst. */
	UPROPERTY() TArray<FSummonResult> History;
	/** Alle trekk som er gjort. */
	UPROPERTY() int32 Pulls = 0;
	UPROPERTY() int32 FreePulls = 0;
	UPROPERTY() bool bWelcomed = false;
	/** Figurer spilleren har faatt utenom trekk, for eksempel i historien. */
	UPROPERTY() TArray<FName> Gifts;

	/** Kalles etter hver runde. true den ene gangen spilleren faar de gratis trekkene. */
	bool Welcome();
	/** Det spilleren har valgt, eller det foerste i listen. Garantien teller videre naar valget byttes. */
	FName GetTarget(const FSummonPool& Pool, ESummonBanner Banner) const;
	bool SetTarget(const FSummonPool& Pool, ESummonBanner Banner, FName Target);
	/** Starlight for saa mange trekk, naar de gratis er trukket fra. */
	int32 GetPrice(ESummonBanner Banner, int32 Count) const;
	bool CanSummon(const FWallet& Wallet, const FSummonPool& Pool, ESummonBanner Banner, int32 Count) const;
	/** Betaler, trekker og legger alt i boken og lommeboken. Tom uten aa endre noe hvis det ikke gaar. 5 stjerner gir alltid det spilleren gaar for. */
	TArray<FSummonResult> Summon(FWallet& Wallet, const FSummonPool& Pool, ESummonBanner Banner, int32 Count, FRandomStream& Random);
	/**
	 * En figur utenom trekk, bare en gang for hver. Har spilleren henne, teller hun som en kopi, akkurat som i et trekk.
	 * Garantiene, antall trekk og historikken er uroert. false uten aa endre noe hvis hun alt er gitt.
	 */
	bool Give(FWallet& Wallet, FName Character, FSummonResult& OutResult);
	/** Hoeyst saa mange trekk til 5 stjerner er sikret. */
	int32 GetPullsToFive(ESummonBanner Banner) const;
	/** Det samme for 4 stjerner eller bedre. */
	int32 GetPullsToFour(ESummonBanner Banner) const;
	/** Hvilken Awakening kopien paa denne plassen gir. Results er de siste trekkene, og kan ha flere kopier. */
	int32 GetAwakening(const TArray<FSummonResult>& Results, int32 Index) const;
	/** Et vaapen med 4 stjerner etter eget valg, for Shards. Bare et spilleren ikke har. false uten aa endre noe hvis det ikke gaar. */
	bool BuyFourStar(FWallet& Wallet, const FSummonPool& Pool, FName Weapon);
	bool CanBuyFourStar(const FWallet& Wallet, const FSummonPool& Pool, FName Weapon) const;
	/** Steg med Temper, 0 til 3. Kommer fra Shards og fra kopier som trekkes. */
	int32 GetTemper(FName Weapon) const;
	/** Det skaden ganges med. */
	static float GetTemperDamage(int32 Steps) { return 1.f + SummonRules::TemperDamage * Steps; }
	bool CanTemper(const FWallet& Wallet, FName Weapon) const;
	/** Ett steg, bare paa et vaapen spilleren har. */
	bool Temper(FWallet& Wallet, FName Weapon);
	FSummonSaving GetSaving(const FWallet& Wallet, const FSummonPool& Pool) const;

	/** Oedelagte tall fra disk skal ikke gi noe som ikke finnes. */
	void Limit();

private:
	int32 DrawStars(ESummonBanner Banner, FRandomStream& Random);
	void Collect(FSummonResult& Result, FWallet& Wallet);
};
