#pragma once

#include "CoreMinimal.h"

/**
 * Inked (Ink): merkede fiender deler smerten. Bare regler og tall, saa de kan testes alene.
 * Skaden spilleren gjoer paa merkede fiender, samles i en sum. Med jevne mellomrom deles en del av den ut i ett gjennomloep,
 * saa kostnaden er den samme enten en eller tusen er merket. Det som deles ut, deles aldri videre.
 */
namespace InkedRules
{
	/** Nye treff starter tiden paa nytt. */
	inline constexpr float Time = 5.f;
	/** Andelen av skaden paa de andre som hver merket fiende ogsaa tar. */
	inline constexpr float Share = 0.2f;
	/** Tiden mellom hver gang summen deles ut. Fast, saa skaden er lik ved alle bildefrekvenser. */
	inline constexpr float Interval = 0.25f;
	/** Det meste en fiende tar per gang. Uten taket ville ett sveip gjennom en tett flokk toemt hele kartet. En vanlig fiende har 20 HP. */
	inline constexpr float MaxPerShare = 3.f;
	/** Saa lenge den roede traaden lyser etter at skade er delt. Bare til tegning. */
	inline constexpr float FlashTime = 0.2f;

	/** Pool er all skaden siden sist, og Own er den delen fienden selv tok. Strength er styrken fra kort. */
	inline float GetDamage(float Pool, float Own, float Strength)
	{
		const float Power = FMath::Max(0.f, Strength);
		return FMath::Min(FMath::Max(0.f, Pool - Own) * Share, MaxPerShare) * Power;
	}
}
