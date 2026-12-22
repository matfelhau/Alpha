#pragma once

#include "CoreMinimal.h"

/** Det et nivaa i Bond aapner. Aldri noe som gjoer angrep sterkere: legges det til noe her, skal det bare vaere til aa se paa. */
enum class EBondGift : uint8 { Chapter, Pose };

struct FBondGift
{
	/** Nivaaet som aapner den. */
	int32 Level = 1;
	EBondGift Kind = EBondGift::Chapter;
	/** Kapittelet eller posituren, fra 0. */
	int32 Index = 0;
};

/** Hvor godt spilleren kjenner en figur. Regnes ut av rundene som er spilt med henne, saa det trengs ingen egen lagring. Tallene er forslag. */
namespace BondRules
{
	inline constexpr int32 MaxLevel = 5;
	inline constexpr int32 NumChapters = 4;
	inline constexpr int32 NumPoses = 3;
	/** Rundene som trengs til hvert nivaa. Det foerste har man fra start. */
	inline constexpr int32 Runs[MaxLevel] = { 0, 3, 8, 15, 25 };

	/** 1 til MaxLevel. */
	HORDESPILL_API int32 GetLevel(int32 RunsPlayed);
	/** Hvor langt det er kommet mot neste nivaa, 0..1. 1 paa det hoeyeste. */
	HORDESPILL_API float GetProgress(int32 RunsPlayed);
	/** Runder igjen til nivaaet. 0 naar det er naadd. */
	HORDESPILL_API int32 GetRunsLeft(int32 RunsPlayed, int32 Level);

	/** Alt som aapnes, stigende. */
	HORDESPILL_API TConstArrayView<FBondGift> GetGifts();
	/** Nivaaet som aapner dette. 1 for det som aldri er laast. */
	HORDESPILL_API int32 GetLevelFor(EBondGift Kind, int32 Index);
	HORDESPILL_API bool IsOpen(EBondGift Kind, int32 Index, int32 RunsPlayed);
}
