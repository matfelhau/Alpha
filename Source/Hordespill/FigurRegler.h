#pragma once

#include "CoreMinimal.h"

/** Smaa valg om figurmodellen, uten modell eller verden, saa de kan testes alene. */
namespace FigurRegler
{
	/** Kasthaanden er hoeyre naar benet heter det, f.eks. RightHand eller mixamorig:RightHand. Ellers venstre. */
	inline bool IsRightHand(FName Bone)
	{
		return Bone.ToString().Contains(TEXT("Right"));
	}

	/** Med Blink i alle materialene blinker figuren hvitt. Mangler ett, blinker hele kroppen av og paa i stedet. */
	inline bool BlinksWithMaterial(TConstArrayView<bool> HasBlink)
	{
		return !HasBlink.Contains(false);
	}
}
