#pragma once

#include "CoreMinimal.h"

/** Hvor alt staar paa tittelskjermen og i hovedmenyen, paa et bilde som er 1920 x 1080. Ren logikk. */
namespace MainPlaces
{
	/** Avstand, plass paa skjermen og hoeyden kameraet ser paa. Likt paa begge, saa bare teksten bytter. */
	inline const FVector Shot(388.0, 0.42, 108.0);
	inline constexpr float Fov = 40.f;

	/** Bunnen av listen, over tastene. */
	inline constexpr float ListBottom = 985.f;
	/** Fra radens venstre kant til teksten. */
	inline constexpr float TextAt = 82.f;

	struct FRow
	{
		FVector2f Place = FVector2f::ZeroVector;
		FVector2f Size = FVector2f::ZeroVector;
		/** Skriftstoerrelsen. */
		float Text = 0.f;
	};

	/** Play er alltid foerst og stoerst. De andre staar i en kolonne, og i to naar de er flere enn sju. */
	HORDESPILL_API FRow GetRow(int32 Index, int32 Count);
	/** Valget ved siden av, i den andre kolonnen. Index naar det ikke er noe der. */
	HORDESPILL_API int32 GetBeside(int32 Index, int32 Count, int32 Step);
	HORDESPILL_API bool HasColumns(int32 Count);
	/** Hvor noe paa bakken vises, fra -1 til venstre til 1 til hoeyre. Figuren som spilles staar i origo. */
	HORDESPILL_API float GetScreenX(const FVector2f& Ground);
	/** Tittelen med det siste ordet paa egen linje. */
	HORDESPILL_API TArray<FString> SplitTitle(const FString& Title);
}
