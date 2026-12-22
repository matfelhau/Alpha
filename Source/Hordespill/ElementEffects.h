#pragma once

#include "CoreMinimal.h"

enum class EHordeElement : uint8;

/** Det et treff legger paa fienden. Kjenner ikke angrepet, saa hugg, kuler og ringer virker likt. */
enum class EHordeEffect : uint8
{
	/** Ogsaa all skade fra effektene selv, saa de aldri utloeser seg selv. */
	None,
	Burning,
	Resonance,
	Rooted,
	/** Reglene staar i SoakedRules.h. */
	Soaked,
	/** Reglene staar i EchoRules.h. */
	Echo,
	/** Reglene staar i CrushedRules.h. */
	Crushed,
	/** Reglene staar i ScrapSim.h. */
	Magnetized,
	/** Reglene staar i InkedRules.h. */
	Inked,
};

/** Alle tallene for effektene. En vanlig fiende har 20 HP. */
namespace ElementEffects
{
	/** Ett ildtreff paa 12 skal vaere nok hvis fienden faar brenne ferdig. Nye treff forlenger, men brenner ikke fortere. */
	inline constexpr float BurnPerSecond = 3.f;
	inline constexpr float BurnTime = 3.f;

	/** Treffet som loeser ut sjokkboelgen. */
	inline constexpr int32 MaxCharges = 5;
	/** Ladningene forsvinner naar fienden faar vaere i fred saa lenge. */
	inline constexpr float ChargeTime = 6.f;
	inline constexpr float WaveDamage = 10.f;
	inline constexpr float WaveRadius = 300.f;
	inline constexpr float WaveKnockback = 700.f;
	/** Hver fiende tar skade fra hoeyst en sjokkboelge i dette tidsrommet, saa ti boelger paa en gang ikke sletter alt. */
	inline constexpr float WaveGuard = 0.25f;

	inline constexpr float RootTime = 1.5f;
	/** Pausen foer fienden kan holdes fast igjen, saa raske angrep ikke laaser den for alltid. */
	inline constexpr float RootGuard = 1.5f;
}

/** Det som ligger paa en fiende. Effektene er uavhengige, saa flere kan ligge der samtidig. Sekunder igjen der ikke annet staar. */
struct FHordeEffects
{
	float Burn = 0.f;
	/** Brannskaden siden forrige skadetall. Telles bare naar noen skal vise dem. */
	float BurnDone = 0.f;
	float ChargeLeft = 0.f;
	float WaveGuard = 0.f;
	float Root = 0.f;
	/** Hvor lenge den har vaert holdt fast denne gangen. */
	float RootAge = 0.f;
	float RootGuard = 0.f;
	float Soak = 0.f;
	/** Til ekkoet slaar, og skaden det har samlet. */
	float Echo = 0.f;
	float EchoDamage = 0.f;
	float Crush = 0.f;
	/** Hvor mange knuste som staar inntil. Telles i hvert steg. */
	int32 Crowd = 0;
	float Magnet = 0.f;
	float Ink = 0.f;
	/** Skaden den selv har lagt i summen siden sist, saa den ikke faar sin egen skade tilbake. */
	float InkGiven = 0.f;
	/** Lyser naar den nettopp tok delt skade. */
	float InkFlash = 0.f;
	/** Til den kan ta skade av en som sprekker igjen. Se AwakeningRules.h. */
	float BurstGuard = 0.f;
	/** Til den kan reagere igjen. Se ReactionRules.h. */
	float ReactGuard = 0.f;
	/** Til sporet kan skade igjen. Litt under null er resten som trekkes fra neste gang, saa takten holder ved alle bildefrekvenser. */
	float TrailGuard = 0.f;
	int32 Charges = 0;
};

/** Det som synes paa kroppen. */
struct FShownEffects
{
	FShownEffects() = default;
	explicit FShownEffects(const FHordeEffects& On) : bBurning(On.Burn > 0.f), bRooted(On.Root > 0.f), bSoaked(On.Soak > 0.f), bEcho(On.Echo > 0.f), bCrushed(On.Crush > 0.f), bMagnetized(On.Magnet > 0.f), bInked(On.Ink > 0.f), Charges(On.Charges) {}

	bool bBurning = false;
	bool bRooted = false;
	bool bSoaked = false;
	bool bEcho = false;
	bool bCrushed = false;
	bool bMagnetized = false;
	bool bInked = false;
	int32 Charges = 0;
	bool IsAny() const { return bBurning || bRooted || bSoaked || bEcho || bCrushed || bMagnetized || bInked || Charges > 0; }
	/** Eget tall for hver blanding, i de KeyBits nederste bitene. */
	static constexpr int32 KeyBits = 10;
	uint16 GetKey() const { return static_cast<uint16>((bBurning ? 1 : 0) | (bRooted ? 2 : 0) | Charges << 2 | (bSoaked ? 32 : 0) | (bEcho ? 64 : 0) | (bCrushed ? 128 : 0) | (bMagnetized ? 256 : 0) | (bInked ? 512 : 0)); }
};

/** En sjokkboelge fra Resonance. Strength er 1 ved full ladning. */
struct FHordeWave
{
	FVector2f Position = FVector2f(0.f, 0.f);
	float Strength = 1.f;
	float GetRadius() const { return ElementEffects::WaveRadius * (0.5f + 0.5f * Strength); }
};

/** En brennende fiende som doede, og den den tente. Bare til tegning. */
struct FHordeLeap
{
	FVector2f From = FVector2f(0.f, 0.f);
	FVector2f To = FVector2f(0.f, 0.f);
};

/** Et ekko fra Time som nettopp slo. Bare til tegning. */
struct FHordeEcho
{
	FVector2f Position = FVector2f(0.f, 0.f);
	float Radius = 0.f;
};

/** Effekten som hoerer til elementet. */
EHordeEffect EffectFor(EHordeElement Element);
