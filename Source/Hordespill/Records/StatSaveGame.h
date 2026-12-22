#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "StatBook.h"
#include "StatSaveGame.generated.h"

/**
 * Statistikken i sin egen fil. En eldre versjon av spillet kjenner ikke filen og lar den ligge,
 * saa tellingen er der fortsatt naar spilleren gaar tilbake til en gammel versjon og fram igjen.
 */
UCLASS()
class HORDESPILL_API UStatSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Version = 0;
	UPROPERTY() FStatBook Stats;

	/** Leser filen, eller kopien hvis filen er oedelagt. En fil som ikke kan leses, tas vare paa ved siden av. */
	static FStatBook Read(const FString& Slot);
	static bool Write(const FString& Slot, const FStatBook& Book);
	static FString GetBackup(const FString& Slot) { return Slot + TEXT("_Backup"); }
	static FString GetUnreadable(const FString& Slot) { return Slot + TEXT("_Unreadable"); }
};
