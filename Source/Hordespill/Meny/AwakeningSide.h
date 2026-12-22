#pragma once

#include "CoreMinimal.h"

class SWidget;

/** Awakening-fanen: en ruter per element der kanten fylles med fullfoerte runder, og hva hver av dem gjoer. */
namespace AwakeningSide
{
	/** Tom for figurer som ikke har noen Awakening ennaa. Bredden er 560. */
	TSharedPtr<SWidget> Build(const UObject* WorldContext, FName Figure);
}
