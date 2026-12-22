#pragma once

#include "CoreMinimal.h"
#include "ChallengeSim.generated.h"

/** Reglene spilleren kan slaa paa foer Endless. Rekkefoelgen er lagret paa disk, saa nye kommer sist. */
enum class EChallenge : uint8 { TwiceHorde, NoHealing, EarlyBosses, Faster, Count };

/** Tallene er forslag. */
namespace ChallengeRules
{
	inline constexpr int32 Num = static_cast<int32>(EChallenge::Count);
	/** Prosent mer Starlight for hver regel. De legges sammen. */
	inline constexpr int32 Bonus[Num] = { 40, 30, 25, 20 };

	/** Ganges med hvor mange fiender som kommer, og hvor mange det er plass til. */
	inline constexpr float HordeScale = 2.f;
	/** Ganges med farten til fiendene og bossene. */
	inline constexpr float SpeedScale = 1.2f;
	/** Ganges med naar i runden bossene kommer. */
	inline constexpr float BossTimeScale = 0.7f;
}

/** Reglene som er slaatt paa. Lagres saa valget huskes, og kopieres naar runden starter saa den ikke endres underveis. */
USTRUCT()
struct HORDESPILL_API FChallenges
{
	GENERATED_BODY()

	/** En bit for hver regel. */
	UPROPERTY() int32 Chosen = 0;

	bool Has(EChallenge Rule) const { return Rule < EChallenge::Count && (Chosen & GetBit(Rule)) != 0; }
	void Set(EChallenge Rule, bool bOn);
	/** Prosent mer Starlight med alle reglene som er paa. */
	int32 GetBonus() const;
	/** Det rundepremien ganges med. Gjelder ikke bonuser utenom tiden. */
	float GetReward() const { return 1.f + GetBonus() / 100.f; }

	float GetHordeScale() const { return Has(EChallenge::TwiceHorde) ? ChallengeRules::HordeScale : 1.f; }
	float GetSpeedScale() const { return Has(EChallenge::Faster) ? ChallengeRules::SpeedScale : 1.f; }
	float GetBossTimeScale() const { return Has(EChallenge::EarlyBosses) ? ChallengeRules::BossTimeScale : 1.f; }
	bool CanHeal() const { return !Has(EChallenge::NoHealing); }

	/** Ukjente regler fra disk, for eksempel fra en nyere utgave, skal ikke telle. */
	void Limit() { Chosen &= (1 << ChallengeRules::Num) - 1; }

private:
	static int32 GetBit(EChallenge Rule) { return 1 << static_cast<int32>(Rule); }
};
