#pragma once

#include "CoreMinimal.h"

/** Hvordan det gikk aa lese en lagret fil. */
enum class ESaveFile : uint8
{
	/** Finnes ikke, saa alt starter tomt. */
	Missing,
	Read,
	/** Innholdet var oedelagt, og filen er lagt til side. */
	Damaged,
	/** Kan ikke leses eller legges til side akkurat naa. Ingenting maa skrives foer den er lest. */
	Locked
};

/** Smaa tekstfiler i Saved/SaveGames. Det spilleren har fra foer, skal aldri bli borte. */
namespace SaveFile
{
	/** Read svarer false naar teksten ikke kan forstaas. En fil som ikke kan aapnes, kan vaere hel, og blir liggende. */
	HORDESPILL_API ESaveFile Load(const FString& Path, TFunctionRef<bool(const FString&)> Read);
	/** Den gamle filen er hel til den nye er skrevet ferdig. */
	HORDESPILL_API bool Save(const FString& Path, const FString& Text);
}
