#pragma once

#include "CoreMinimal.h"

struct FStatDel;
struct FStatVisning;
namespace RundeTegning { struct FPen; }

/** Statistics: gruppene til venstre, og tallene i to spalter. */
namespace StatistikkSide
{
	// Plassene som kan klikkes, ved 1920 x 1080.
	inline constexpr float Left = 100.f;
	inline constexpr float Top = 204.f;
	inline constexpr float RowWidth = 310.f;
	inline constexpr float RowHeight = 60.f;
	inline constexpr float RowGap = 12.f;
	/** Spaltene med tall staar mellom disse. */
	inline constexpr float PartsTop = 352.f;
	inline constexpr float PartsBottom = 990.f;

	/** Hoeyden paa en del, med luften under. */
	HORDESPILL_API float GetHeight(const FStatDel& Part);
	void Draw(const RundeTegning::FPen& Pen, const FStatVisning& View, int32 Marked);
}
