#pragma once

#include "CoreMinimal.h"

/** Et bilde i minnet, rad for rad ovenfra. */
struct FDelebilde
{
	int32 Width = 0;
	int32 Height = 0;
	TArray<FColor> Pixels;

	bool IsValid() const { return Width > 0 && Height > 0 && Pixels.Num() == Width * Height; }
	/** Delen av bildet innenfor Area. Det som er utenfor kanten, kuttes. Tomt hvis ingenting er igjen. */
	HORDESPILL_API FDelebilde Crop(const FIntRect& Area) const;
};

namespace BildeUtklipp
{
	/** Legger bildet paa utklippstavlen. false naar det ikke gaar, eller systemet ikke er Windows. */
	bool Copy(const FDelebilde& Image);
}
