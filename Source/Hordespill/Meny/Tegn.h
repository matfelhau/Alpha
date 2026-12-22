#pragma once

#include "CoreMinimal.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"

/** De fylte tegnene paa kortene og elementene. Formene ligger i TegnData.inl, som Verktoy/lag_tegn.py lager. */
namespace Tegn
{
	/** En flate delt i trekanter. Punktene er x, y i et felt paa omtrent -1..1, og Rings er antall punkter i hver kant. */
	struct FShape
	{
		TConstArrayView<float> Points;
		TConstArrayView<uint16> Faces;
		TConstArrayView<uint16> Rings;
	};
	struct FSign
	{
		const TCHAR* Name;
		FShape Light;
		/** Den moerke siden, oppaa Light. */
		FShape Shade;
	};

	/** Hvor stort tegnet er i forhold til ruteren det staar i. */
	inline constexpr float Share = 0.45f;

	/** nullptr naar tegnet ikke finnes. */
	HORDESPILL_API const FSign* Find(FName Name);
	/** Fargen paa den moerke siden. */
	HORDESPILL_API FLinearColor GetShade(const FLinearColor& Tint);
	/** Scale er piksler per enhet. false naar tegnet ikke finnes, og da er ingenting tegnet. */
	bool Draw(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Scale, FName Name, const FLinearColor& Tint);
}
