#pragma once

#include "CoreMinimal.h"

namespace RundeTegning { struct FPen; }

/**
 * Et lite bilde av evnen i bruk, tegnet for haand og i loekke. Brukes til filmen fra spillet ligger i Content/Meny/Bilder/Film.
 * Tidspunktene er laget for aa vaere tydelige, og foelger ikke tallene i runden.
 */
namespace Evnefilm
{
	/** Sekunder foer den begynner paa nytt. */
	inline constexpr float Length = 3.2f;
	inline constexpr int32 NumEnemies = 22;

	/** Naar evnen treffer en fiende paa dette stedet, i punkter fra spilleren. Negativt naar den ikke gjoer det. */
	HORDESPILL_API float GetHitTime(FName Ability, const FVector2f& Offset);
	/** Fiendene staar likt i hver runde av filmen. */
	HORDESPILL_API FVector2f GetEnemy(int32 Index);
	/** false for en evne den ikke kan vise. */
	HORDESPILL_API bool Knows(FName Ability);
	void Draw(const RundeTegning::FPen& Pen, FName Ability, float Time, const FVector2f& Place, const FVector2f& Size, const FLinearColor& Tint);
}
