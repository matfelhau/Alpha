#pragma once

#include "CoreMinimal.h"
#include "../Meny/RundeTegning.h"
#include "RushView.h"

struct FSlateBrush;

/** Sidene for Boss Rush. */
namespace RushDrawing
{
	/** Bildet av en boss, eller null. */
	using FFindBoss = TFunctionRef<const FSlateBrush*(FName Key)>;

	struct FCard
	{
		FVector2f Place;
		FVector2f Size;
	};
	/** Kortene blir smalere naar det er mange bosser. */
	FCard GetCard(int32 Index, int32 Count, float Width);

	/** Hele skjermen. Engen bak synes svakt. */
	void DrawPage(const RundeTegning::FPen& Pen, const FRushView& View, FFindBoss FindBoss);
	bool IsOverStart(float Width, const FVector2f& Place);

	/** Resultatet, med figuren synlig til hoeyre. Knappene er de samme som i Story: 0 er Continue og 1 er Home. */
	void DrawDone(const RundeTegning::FPen& Pen, const FRushDoneView& View, int32 Marked, FFindBoss FindBoss, const FSlateBrush& Starlight, float Time);

	/** Bossene og tidene ved venstre kant mens runden er i gang, med overkanten i Top. */
	void DrawRun(const RundeTegning::FPen& Pen, const FRushRunView& View, float Top);
	float GetRunHeight(int32 NumRows);
}
