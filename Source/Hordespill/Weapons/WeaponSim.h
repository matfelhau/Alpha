#pragma once

#include "CoreMinimal.h"
#include "../HordeSim.h"
#include "../Upgrades/FusionRules.h"

/** Den passive effekten til et vaapen. Vaapenet selv vises ikke i runden. */
enum class EWeaponEffect : uint8
{
	None,
	/** Heartbreaker: hvert fjerde angrep naar dobbelt saa langt ut. */
	WideFourth,
	/** Dawnless: hvert femte angrep gaar hele veien rundt. */
	FullCircleFifth,
	/** Wayside: litt liv naar ett sveip dreper mange. */
	SweepHeal,
	/** First Light: det foerste treffet paa hver fiende gjoer dobbel skade. */
	FirstHit,
	/** Last Harvest: dreper fiender med lite liv igjen, men ikke bosser. */
	Execute,
	/** Garage Days: lydringene dytter fiendene langt bort. */
	Push,
};

namespace WeaponRules
{
	constexpr int32 WideEvery = 4;
	constexpr float WideFactor = 2.f;
	constexpr int32 FullCircleEvery = 5;
	/** Saa mange maa ett sveip drepe, og saa stor del av fullt liv gir det. Flere drap gir ikke mer. */
	constexpr int32 SweepHealKills = 5;
	constexpr float SweepHealShare = 0.02f;
	constexpr float FirstHitDamage = 2.f;
	constexpr float ExecuteBelow = 0.15f;
	constexpr float PushFactor = 6.f;
	constexpr int32 WaveEvery = 3;
	/** Heartbreaker hos Lyric, saa lenge kjeden til Drop er full. */
	constexpr int32 WideEveryFullChain = 2;
	/** Last Harvest hos Juniper: rekkevidden til hver blomst i Harvest. */
	constexpr float HarvestArea = 1.25f;

	/** None for vaapen som ikke har en effekt i spillet ennaa. */
	HORDESPILL_API EWeaponEffect GetEffect(FName Weapon);
	/** Teksten paa Weapon-siden. Tom for None. */
	HORDESPILL_API FString GetText(EWeaponEffect Effect);
	/** Det vaapenet gir i tillegg til figuren det er signaturen til. Tom naar vaapenet ikke gir noe ekstra. */
	HORDESPILL_API FString GetSignatureText(EWeaponEffect Effect, const FString& Character);
}

/** Hva vaapenet gjoer med ett grunnangrep. */
struct FWeaponAttack
{
	/** Faktor paa rekkevidden. */
	float Area = 1.f;
	/** Faktor paa skaden. */
	float Damage = 1.f;
	bool bFullCircle = false;
	/** Sveipet sender en boelge ut gjennom horden. */
	bool bWave = false;
	/** Boelgen gaar hele veien rundt. */
	bool bWaveAround = false;
	/** Faktor paa skaden i boelgen. */
	float WaveDamage = 1.f;
	/** Ekko etter lydringen. */
	int32 Echoes = 0;
	bool IsSpecial() const { return bFullCircle || Area > 1.f || Damage > 1.f; }
};

/** Teller grunnangrepene i en runde. Kjenner verken figuren eller horden, saa den kan testes alene. */
class HORDESPILL_API FWeaponSim
{
public:
	/** bInSignature: figuren har sitt eget signaturvaapen. */
	void Reset(EWeaponEffect InEffect, bool bInSignature = false);
	/** Virker fra neste grunnangrep, og ut runden. */
	void SetFusion(EHordeFusion InFusion) { Fusion = InFusion; }
	EWeaponEffect GetEffect() const { return Effect; }
	/** Kalles en gang naar et grunnangrep starter. bFullChain: kjeden til Drop er full. */
	FWeaponAttack NextAttack(bool bFullChain = false);
	/** Andelen av fullt liv spilleren faar etter et sveip som drepte Kills. */
	float GetSweepHeal(int32 Kills) const;
	/** Faktor paa dyttet i grunnangrepet. */
	float GetKnockback() const { return Effect == EWeaponEffect::Push ? WeaponRules::PushFactor : 1.f; }
	/** Faktor paa rekkevidden til blomstene i Harvest. */
	float GetHarvestArea() const { return bSignature && Effect == EWeaponEffect::Execute ? WeaponRules::HarvestArea : 1.f; }
	/** Det horden trenger for aa regne ut treffene. */
	FHordeHitBonus GetHitBonus() const;

private:
	EWeaponEffect Effect = EWeaponEffect::None;
	EHordeFusion Fusion = EHordeFusion::None;
	int32 Attacks = 0;
	bool bSignature = false;
};
