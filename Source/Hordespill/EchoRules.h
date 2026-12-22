#pragma once

#include "CoreMinimal.h"

/**
 * Echo (Time): en del av skaden treffer samme fiende en gang til. Bare regler og tall, saa de kan testes alene.
 * Hver fiende har plass til ett ekko. Treff mens det venter, legges til i det samme, saa ingenting maa lagres per treff.
 */
namespace EchoRules
{
	/** Fra det foerste treffet til ekkoet slaar. Nye treff utsetter det ikke, ellers kom det aldri mot raske angrep. */
	inline constexpr float Delay = 2.f;
	/** Ett treff paa 12 og ekkoet skal vaere nok til en vanlig fiende med 20 HP, som for Burning. */
	inline constexpr float Share = 0.7f;

	/** Det ekkoet faar av et treff. Damage er skaden fienden faktisk tok. Strength er styrken fra kort. */
	inline float GetDamage(float Damage, float Strength) { return FMath::Max(0.f, Damage) * Share * FMath::Max(0.f, Strength); }
	/** 0 rett etter treffet, 1 naar ekkoet slaar. */
	inline float GetProgress(float Left) { return FMath::Clamp(1.f - Left / Delay, 0.f, 1.f); }
}
