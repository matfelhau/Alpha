#pragma once

#include "CoreMinimal.h"

/** En versjon av spillet, slik spilleren ser den paa Updates. All tekst paa engelsk. */
struct FMenyVersjon
{
	/** Samme navn som taggen spill-v1, uten «spill-». */
	FString Version;
	/** 2026-12-22 */
	FString Date;
	FString Title;
	TArray<FString> Changes;
};

/** Versjonsloggen i Config/Versions.json. Nye versjoner legges oeverst i filen, uten aa endre kode. */
namespace MenyVersjoner
{
	/** Oppfoeringer uten versjon hoppes over. Er teksten ikke gyldig JSON, blir listen tom. */
	HORDESPILL_API TArray<FMenyVersjon> Parse(const FString& Json);
	/** Nyeste foerst. Leses en gang, og er tom hvis filen mangler. */
	HORDESPILL_API const TArray<FMenyVersjon>& All();
	/** Versjonen som spilles, eller tom. */
	HORDESPILL_API FString GetCurrent();
}
