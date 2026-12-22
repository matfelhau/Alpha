#pragma once

#include "CoreMinimal.h"

struct FRekordVisning;
namespace RundeTegning { struct FPen; }

/** Records og Field Guide, tegnet rett paa flaten. Figuren og fienden staar i verdenen bak. */
namespace RekordSide
{
	// Plassene som kan klikkes, ved 1920 x 1080.
	inline constexpr float RowTop = 660.f;
	inline constexpr float RowHeight = 64.f;
	inline constexpr float RowWidth = 970.f;
	inline constexpr int32 NumRows = 5;
	inline constexpr float Left = 100.f;
	inline constexpr float CardTop = 826.f;
	inline constexpr float CardHeight = 148.f;
	inline constexpr float CardGap = 9.f;
	/** Det markerte kortet er saa mye hoeyere, oppe og nede. */
	inline constexpr float CardLift = 10.f;

	/** Den foerste raden som vises, saa den markerte alltid er synlig. */
	HORDESPILL_API int32 GetFirstRow(int32 Marked, int32 Count);
	/** Bredden paa et kort nederst i Field Guide. Alle faar plass i 1720. */
	HORDESPILL_API float GetCardWidth(int32 Count);

	void DrawRecords(const RundeTegning::FPen& Pen, const FRekordVisning& View, int32 Marked);
	void DrawFieldGuide(const RundeTegning::FPen& Pen, const FRekordVisning& View, int32 Marked);
}
