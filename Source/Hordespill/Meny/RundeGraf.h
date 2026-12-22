#pragma once

#include "CoreMinimal.h"

struct FRundeResultat;
namespace RundeTegning { struct FPen; }

/** Your run: den andre siden paa resultatskjermen. */
namespace RundeGraf
{
	/** Toppen av skalaen: 1, 2 eller 5 ganger en tierpotens, og aldri under Highest. */
	HORDESPILL_API float GetScaleTop(float Highest);
	/** Sekunder mellom merkene paa tidslinja, saa det blir hoeyst atte. */
	HORDESPILL_API float GetTimeStep(float Seconds);
	/**
	 * Plassene til kortene fra 0 til Width, saa naer tiden sin som mulig uten at to staar tettere enn Gap.
	 * Er det for mange til det, staar de jevnt.
	 */
	HORDESPILL_API TArray<float> GetPlaces(TConstArrayView<float> Wanted, float Width, float Gap);

	void Draw(const RundeTegning::FPen& Pen, const FRundeResultat& Result);
}
