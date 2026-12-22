#pragma once

#include "CoreMinimal.h"
#include "BondSim.h"

/** Historien om en figur, paa engelsk. Tekstene er forslag til Mathias har lest dem. */
struct FFigurHistorie
{
	const TCHAR* Figure = TEXT("");
	const TCHAR* Quote = TEXT("");
	const TCHAR* Likes = TEXT("");
	const TCHAR* Dislikes = TEXT("");
	const TCHAR* Chapters[BondRules::NumChapters] = {};
};

namespace FigurHistorie
{
	/** null naar historien ikke er skrevet. */
	HORDESPILL_API const FFigurHistorie* Find(FName Figure);
	HORDESPILL_API TConstArrayView<FFigurHistorie> All();
}
