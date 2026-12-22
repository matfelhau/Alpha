#pragma once

#include "CoreMinimal.h"

struct FKortsamling;
namespace RundeTegning { struct FPen; }

/** Cards: alle kortene i spillet til venstre, og det markerte til hoeyre. */
namespace KortSide
{
	// Plassene som kan klikkes, ved 1920 x 1080.
	inline constexpr int32 Columns = 5;
	/** Radene som faar plass samtidig. */
	inline constexpr int32 NumRows = 3;
	inline constexpr float Left = 100.f;
	inline constexpr float Top = 196.f;
	inline constexpr float CardWidth = 190.f;
	inline constexpr float CardHeight = 236.f;
	inline constexpr float Gap = 14.f;

	/** Den foerste raden som vises, saa det markerte kortet alltid er synlig. */
	HORDESPILL_API int32 GetFirstRow(int32 Marked, int32 Count);
	/** Bortover til neste eller forrige kort, og opp eller ned i samme kolonne. Gaar rundt i endene. */
	HORDESPILL_API int32 Step(int32 Marked, int32 Count, int32 Across, int32 Down);
	void Draw(const RundeTegning::FPen& Pen, const FKortsamling& View, int32 Marked);
}
