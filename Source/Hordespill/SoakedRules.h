#pragma once

#include "CoreMinimal.h"

/**
 * Soaked (Water): fienden blir tregere og lettere aa dytte. Bare regler og tall, saa de kan testes alene.
 * FHordeSim holder tiden som er igjen for hver fiende.
 */
namespace SoakedRules
{
	/** Nye treff starter tiden paa nytt, og gjoer ikke fienden enda tregere. */
	inline constexpr float Time = 4.f;
	/** Hvor mye av farten som blir borte. */
	inline constexpr float Slow = 0.4f;
	/** Taket naar effekten er styrket. Vann bremser, men holder aldri fast. Det er Bloom sin rolle. */
	inline constexpr float MaxSlow = 0.65f;
	/** Ekstra dytt paa en fiende som alt var vaat. */
	inline constexpr float ExtraPush = 0.6f;
	inline constexpr float MaxExtraPush = 1.2f;
	/** Den siste delen toerker den, saa farten ikke hopper tilbake. */
	inline constexpr float DryTime = 0.5f;

	/** 1 er helt vaat, 0 er toerr. */
	inline float GetWetness(float Left) { return FMath::Clamp(Left / DryTime, 0.f, 1.f); }

	/** Ganges med farten. Strength er styrken fra kort. Resistance er 1 for en vanlig fiende, og lavere for store. */
	inline float GetSpeedFactor(float Left, float Strength, float Resistance)
	{
		const float Most = FMath::Min(Slow * FMath::Max(0.f, Strength), MaxSlow);
		return 1.f - Most * FMath::Clamp(Resistance, 0.f, 1.f) * GetWetness(Left);
	}

	/** Ganges med dyttet. Kalles med tiden fra foer treffet, saa det foerste vannet ikke gir ekstra. */
	inline float GetPushFactor(float LeftBefore, float Strength)
	{
		return LeftBefore > 0.f ? 1.f + FMath::Min(ExtraPush * FMath::Max(0.f, Strength), MaxExtraPush) : 1.f;
	}
}
