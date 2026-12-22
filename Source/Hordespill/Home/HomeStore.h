#pragma once

#include "CoreMinimal.h"
#include "../Goals/GoalSim.h"
#include "HomeBook.h"
#include "HomeStore.generated.h"

/** Det som ligger i filen. Navnene paa feltene kan ikke byttes. */
USTRUCT()
struct FHomeSave
{
	GENERATED_BODY()

	UPROPERTY() FHomeBook Home;
	UPROPERTY() FGoalBook Goals;
};

/**
 * Maalene og hovedmenyen i Saved/SaveGames/Home.json. Egen fil ved siden av lommeboken, saa ingen maal kan hentes paa nytt
 * etter at spilleren har vaert innom en eldre versjon av spillet.
 */
namespace HomeStore
{
	HORDESPILL_API FString GetPath();
	HORDESPILL_API FString Write(const FHomeSave& Save);
	/** false uten aa endre noe naar teksten ikke kan leses. */
	HORDESPILL_API bool Read(const FString& Text, FHomeSave& Out);

	/** Tom naar filen mangler. En fil som ikke kan leses, legges til side. */
	HORDESPILL_API FHomeSave Load(const FString& Path);
	/** Den gamle filen er hel til den nye er skrevet ferdig. */
	HORDESPILL_API bool Save(const FString& Path, const FHomeSave& Save);
}
