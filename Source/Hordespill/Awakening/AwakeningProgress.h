#pragma once

#include "CoreMinimal.h"
#include "AwakeningRules.h"

/** Hvor langt spilleren er kommet med Awakening. Leser bare, statistikken teller og lagrer rundene. */
namespace AwakeningProgress
{
	/** Fullfoerte runder med figuren og elementet. -HordeAwakening gir alle, til bilder og proeving. */
	HORDESPILL_API int32 GetCompleted(const UObject* WorldContext, FName Figure, EHordeElement Element);
	/** Det som virker i runden for figuren. */
	HORDESPILL_API FHordeAwakening Get(const UObject* WorldContext, FName Figure);
}
