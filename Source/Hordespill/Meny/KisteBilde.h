#pragma once

#include "CoreMinimal.h"

/**
 * Hvor alt staar paa skjermen Boss Chest, ved 1920 x 1080. Kisten har fem plasser til steiner, en under hvert kort.
 * Steinen har fargen til stjernene paa kortet sitt. Med ett eller tre kort er plassene ytterst tomme.
 */
namespace KisteBilde
{
	inline constexpr int32 NumSlots = 5;

	struct FRect
	{
		FVector2f Place = FVector2f(0.f, 0.f);
		FVector2f Size = FVector2f(0.f, 0.f);
	};

	/** Kisten med gulvet og skyggen. Bildet er dobbelt saa stort, til skjermer i 4K. */
	HORDESPILL_API FRect GetChest();
	/** Feltet oppi kisten som bildene av steinene dekker. */
	HORDESPILL_API FRect GetGems();
	/** Plassen til et kort, 0 til 4 fra venstre. Det beste kortet (Num / 2) er alltid paa plassen i midten. */
	HORDESPILL_API int32 GetSlot(int32 Place, int32 Num);
	/** Delen av feltet som hoerer til plassen, paa skjermen. Delene dekker feltet uten aa overlappe. */
	HORDESPILL_API FRect GetGem(int32 Slot);
	/** Kortet paa plassen. Det i midten er stoerst. */
	HORDESPILL_API FRect GetCard(int32 Slot);

	/** Nivaaet paa kortet: «+2  Level 3 › 5», «Level 2 › 3» eller «New». Tomme deler vises ikke. */
	struct FLevelLine
	{
		FString Gain;
		FString From;
		FString To;
	};
	HORDESPILL_API FLevelLine GetLevelLine(int32 Level, int32 Gain, int32 MaxLevel);
}
