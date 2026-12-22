#pragma once

#include "CoreMinimal.h"
#include "../HordeRoster.h"
#include "../Records/RunRank.h"

struct FStatBook;
namespace RundeTegning { struct FPen; }

/** Et kort spilleren hadde i en runde. */
struct FHistoriekort
{
	FName Icon;
	/** Faar fargen til elementet. */
	bool bElement = false;
	bool bMaxed = false;
	EHordeElement Element = EHordeElement::Fire;
};

/** En runde slik Run History viser den. */
struct FHistorierad
{
	/** Plassen i FStatBook::Past. */
	int32 Index = INDEX_NONE;
	FName Character;
	EHordeElement Element = EHordeElement::Fire;
	FString Time;
	FString Name;
	FString Kills;
	FString Day;
	ERunRank Rank = ERunRank::C;
	TArray<FHistoriekort> Cards;
};

/** Run History: de siste rundene, nyeste oeverst. */
namespace RundeHistorie
{
	inline constexpr float Left = 100.f;
	inline constexpr float Top = 200.f;
	inline constexpr float RowWidth = 1720.f;
	inline constexpr float RowHeight = 138.f;
	inline constexpr float RowGap = 14.f;
	/** Flere kort enn dette vises ikke. */
	inline constexpr int32 MaxCards = 8;

	/** Today, Yesterday eller Dec 22. */
	HORDESPILL_API FString GetDay(const FDateTime& When, const FDateTime& Now);
	HORDESPILL_API TArray<FHistorierad> Read(const FStatBook& Book, const FDateTime& Now);
	void Draw(const RundeTegning::FPen& Pen, const TArray<FHistorierad>& Rows, int32 Marked);
}
