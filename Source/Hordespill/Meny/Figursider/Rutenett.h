#pragma once

#include "CoreMinimal.h"
#include "Figurside.h"

/** Markeringen i et rutenett. Tastene flytter den, og den stopper i kantene. */
struct FRutenett
{
	int32 Count = 0;
	int32 Columns = 1;
	int32 Marked = 0;

	/** true naar tasten er en pil, ogsaa i kanten. */
	bool Move(ESidetast Pressed)
	{
		const int32 Step = Pressed == ESidetast::Left ? -1 : Pressed == ESidetast::Right ? 1 : Pressed == ESidetast::Up ? -Columns : Pressed == ESidetast::Down ? Columns : 0;
		if (Step == 0) { return false; }
		int32 Next = Marked + Step;
		// Ned fra en rad som er lengre enn den siste, gir den siste ruten.
		if (Pressed == ESidetast::Down && Next >= Count && Marked / Columns < (Count - 1) / Columns) { Next = Count - 1; }
		const bool bSideways = Pressed == ESidetast::Left || Pressed == ESidetast::Right;
		if (Next >= 0 && Next < Count && (!bSideways || Next / Columns == Marked / Columns)) { Marked = Next; }
		return true;
	}
};
