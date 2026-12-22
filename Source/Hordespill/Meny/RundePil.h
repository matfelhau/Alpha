#pragma once

#include "CoreMinimal.h"

/** Noe spilleren vil finne igjen: en boss eller en kiste. */
struct FRundePil
{
	/** Tegnet i ruteren, og fargen paa det. */
	FName Icon;
	FLinearColor Tint = FLinearColor::White;
	FString Name;
	int32 Meters = 0;
	/** Mot maalet paa skjermen, med lengde 1. */
	FVector2f Direction = FVector2f(1.f, 0.f);
};

namespace RundePil
{
	/** Er maalet godt nok innenfor skjermen til aa klare seg uten pil? Place er 0..1 i begge retninger. */
	HORDESPILL_API bool IsSeen(const FVector2f& Place);
	/** Plassen til ruteren paa en skjerm som er W x H: fra From langs Direction, til den moeter delene som staar i kantene. */
	HORDESPILL_API FVector2f GetPlace(const FVector2f& From, const FVector2f& Direction, float W, float H);
	/** Flytter en ruter innover naar den ellers dekker en som alt staar der, f.eks. naar kisten og bossen er samme vei. */
	HORDESPILL_API FVector2f Separate(const FVector2f& Place, const FVector2f& Direction, TConstArrayView<FVector2f> Taken);
}
