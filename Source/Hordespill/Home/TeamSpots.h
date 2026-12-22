#pragma once

#include "CoreMinimal.h"

/** Plassene bak figuren i hovedmenyen. Ren logikk. */
namespace TeamSpots
{
	inline constexpr int32 Num = 6;

	/** I cm. Figuren som spilles staar i origo, og kameraet ser langs +X. */
	HORDESPILL_API FVector2f GetPlace(int32 Spot);
	/** Hvor hun ser, i grader. Look er 0 naar hun ser mot kameraet, og 1 naar hun ser rett paa den som spilles. */
	HORDESPILL_API float GetYaw(int32 Spot, float Look);
	/**
	 * Hvem som staar hvor, som plass i figurlisten eller INDEX_NONE. Bare de med true i CanStand er med, og aldri Selected.
	 * De som alt staar der, blir staaende, og den som nettopp ble byttet ut, faar plassen til den nye.
	 */
	HORDESPILL_API void Assign(TArray<int32>& Spots, TConstArrayView<bool> CanStand, int32 Selected);
}
