#pragma once

#include "CoreMinimal.h"
#include "../Stats/CharacterStats.h"

class UHordeSelection;
namespace RundeTegning { struct FPen; }

/** Stats paa hver figur, og Compare med tre figurer ved siden av hverandre. */
namespace StatSide
{
	inline constexpr int32 NumColumns = 3;
	/** Midten av kolonnene ved 1920 x 1080. Figurene staar i verdenen bak, rett over dem. */
	inline constexpr float FirstColumn = 425.f;
	inline constexpr float ColumnStep = 535.f;
	inline constexpr float ColumnWidth = 452.f;
	inline constexpr float RowHeight = 40.f;

	/** Kameraet paa Compare: tre figurer fra hatten til laarene. */
	inline const FVector Shot(610.0, 0.0, 113.0);
	/** Hvor til siden figuren over kolonnen staar i verdenen, i cm. */
	HORDESPILL_API double GetPlace(int32 Column);

	HORDESPILL_API const TCHAR* GetName(EHordeStat Stat);
	HORDESPILL_API FName GetIcon(EHordeStat Stat);
	/** «17», «1.82 / s», «4.0 m» eller «15%». */
	HORDESPILL_API FString Format(EHordeStat Stat, float Value);
	/** Det vaapenet gir, med fortegn. Tom naar det ikke gir noe. */
	HORDESPILL_API FString FormatWeapon(const FHordeStatLine& Line);

	/** Plassene i MenyFigurer::All() som kan sammenlignes. Figurer uten bestemte tall er ikke med. */
	HORDESPILL_API TArray<int32> GetComparable();
	/** De som vises samtidig, med den markerte alltid synlig. */
	HORDESPILL_API TArray<int32> GetColumns(const TArray<int32>& Comparable, int32 Marked);
	/** Neste figur som kan sammenlignes, rundt i endene. */
	HORDESPILL_API int32 Step(const TArray<int32>& Comparable, int32 Marked, int32 Direction);
	HORDESPILL_API TArray<FHordeStatLine> Read(UHordeSelection* Selection, int32 Figure);

	void DrawStats(const RundeTegning::FPen& Pen, const TArray<FHordeStatLine>& Lines, const FString& Weapon);
	void DrawCompare(const RundeTegning::FPen& Pen, UHordeSelection* Selection, int32 Marked);
}
