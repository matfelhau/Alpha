#pragma once

#include "CoreMinimal.h"
#include "HavenSim.h"

/**
 * Det Haven husker, i Saved/SaveGames/Haven.json. Egen fil, for en eldre versjon som skriver Home.json paa nytt, ville mistet det den ikke kjenner.
 * Her staar bare det spilleren har valgt. Nivaaet regnes ut av rekordene.
 */
namespace HavenStore
{
	HORDESPILL_API FString GetPath();
	HORDESPILL_API FString Write(const FHavenBook& Book);
	/** false uten aa endre noe naar teksten ikke kan leses. */
	HORDESPILL_API bool Read(const FString& Text, FHavenBook& Out);

	/** Tom naar filen mangler. En oedelagt fil legges til side. Er bLocked satt, maa ingenting lagres foer filen er lest. */
	HORDESPILL_API FHavenBook Load(const FString& Path, bool* bLocked = nullptr);
	HORDESPILL_API bool Save(const FString& Path, const FHavenBook& Book);
}
