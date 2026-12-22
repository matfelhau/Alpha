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
};

/** Effekten som hoerer til elementet. */
EHordeEffect EffectFor(EHordeElement Element);
