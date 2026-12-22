#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "RecordBook.h"
#include "StatBook.h"
#include "../Shop/ProgressSaveGame.h"
#include "StatSaveGame.generated.h"

/** Alt spilleren har spilt, slik det ligger i filen. */
struct FRunHistory
{
	FRecordBook Records;
	FStatBook Stats;
};

/**
 * Rekordene og statistikken i sin egen fil. En eldre versjon av spillet kjenner ikke filen og lar den ligge,
 * saa tellingen er der fortsatt naar spilleren gaar tilbake til en gammel versjon og fram igjen.
 */
UCLASS()
class HORDESPILL_API UStatSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 2;
	/** Den foerste med Boss Rush. */
	static constexpr int32 FirstRush = 2;

	/** Okes naar innholdet endres slik at en eldre utgave av spillet ikke forstaar det. */
	UPROPERTY() int32 Version = 0;
	UPROPERTY() FRecordBook Records;
	UPROPERTY() FStatBook Stats;

	static FString GetBackup(const FString& Slot) { return Slot + TEXT("_Backup"); }
	static FString GetUnreadable(const FString& Slot) { return Slot + TEXT("_Unreadable"); }
	static FString GetNewer(const FString& Slot, int32 Version) { return FString::Printf(TEXT("%s_Version%d"), *Slot, Version); }
};

/** Leser og skriver statistikken, etter de samme reglene som FProgressStore. */
class HORDESPILL_API FStatStore
{
public:
	explicit FStatStore(const FString& InSlot, TSharedRef<FProgressDisk> InDisk = MakeShared<FProgressDisk>()) : Slot(InSlot), Disk(InDisk) {}

	/** Leser filen, eller kopien hvis filen ikke kan leses. Uten noen av dem er historikken tom. */
	FRunHistory Read();
	/**
	 * Kopien skrives foerst naar filen er trygt lagret, saa en av dem alltid er hel.
	 * En fil som ikke kan leses, og en fra en nyere utgave av spillet, skal vaere tatt vare paa foerst. Gaar ikke det, skrives ingenting, og svaret er false.
	 */
	bool Write(const FRunHistory& History, int32 Version = UStatSaveGame::CurrentVersion);

	/** Rekordene ligger i en kopi som ikke kan leses ennaa. Da skrives ingenting. */
	bool IsWaiting() const { return bWaiting; }
	/** En eldre utgave av spillet skriver filen uten Boss Rush. Da hentes rekordene fra kopien den tok foerst. false naar kopien fortsatt er laast. */
	bool Recover(FRunHistory& History);

private:
	struct FCopy
	{
		FString From;
		FString To;
	};

	/** bLocked settes naar filen finnes, men ikke kan leses akkurat naa. */
	UStatSaveGame* Load(const FString& From, bool* bLocked = nullptr) const;
	/** Proever kopiene som mangler. true naar alle er lagret. */
	bool KeepCopies();

	FString Slot;
	TSharedRef<FProgressDisk> Disk;
	TArray<FCopy> Missing;
	bool bWaiting = false;
};
