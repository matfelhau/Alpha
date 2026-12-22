#pragma once

#include "CoreMinimal.h"
#include "../HordeRoster.h"
#include "../Records/StatBook.h"

struct FCardId;
struct FMenyKort;

namespace Korttekst
{
	/** Kortet slik det vises foer det er tatt. */
	HORDESPILL_API FMenyKort Make(const FCardId& Id);
}

/** Et kort slik samlingen viser det. */
struct FSamlekort
{
	FName Key;
	FName Icon;
	/** Navnet og teksten er skjult til kortet er funnet. */
	FString Name;
	FString Text;
	bool bFound = false;
	/** Faar fargen til elementet. */
	bool bElement = false;
	EHordeElement Element = EHordeElement::Fire;
	int32 Picked = 0;
	int32 Stars = 0;
	/** Prosent av gangene det ble vist. INDEX_NONE naar det aldri er vist blant tre. */
	int32 Rate = INDEX_NONE;
	/** Det kortet gir til sammen paa hvert nivaa, i prosent. */
	TArray<int32> Effect;
	/** Navn og verdi, ovenfra. */
	TArray<TPair<FString, FString>> Facts;
};

/** Alt siden Cards viser. Leses en gang, naar siden aapnes. */
struct HORDESPILL_API FKortsamling
{
	/** Alle kortene i spillet, i fast rekkefoelge. */
	TArray<FSamlekort> Cards;
	int32 Found = 0;

	static FKortsamling Read(const FStatBook& Book);
};
