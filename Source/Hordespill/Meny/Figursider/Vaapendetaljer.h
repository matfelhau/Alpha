#pragma once

#include "CoreMinimal.h"

/** Et punkt paa et vaapen, og det det forteller. */
struct FVaapendetalj
{
	FString Title;
	FString Text;
	/** Hvor det sitter naar vaapenet staar rett opp med forsiden fram: X fra venstre (-1) til hoeyre (1), Y fra bunnen (-1) til toppen (1). */
	FVector2f Place = FVector2f(0.f, 0.f);
};

namespace Vaapendetaljer
{
	/** Tom for vaapen ingen har skrevet om ennaa. */
	HORDESPILL_API TArray<FVaapendetalj> Find(FName Weapon);
}
