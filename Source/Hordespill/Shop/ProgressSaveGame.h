#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "WalletSim.h"
#include "ProgressSaveGame.generated.h"

/** Framgangen spilleren beholder mellom rundene, i Saved/SaveGames. */
UCLASS()
class HORDESPILL_API UProgressSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 1;

	/** Okes naar innholdet endres slik at en eldre utgave av spillet ikke forstaar det. */
	UPROPERTY() int32 Version = 0;
	UPROPERTY() FWallet Wallet;

	/**
	 * Leser filen, eller kopien hvis filen er oedelagt. Uten noen av dem blir lommeboken tom.
	 * En fil som ikke kan leses, og en fra en nyere utgave av spillet, tas vare paa ved siden av foer noe skrives over.
	 */
	static FWallet Read(const FString& Slot);
	/** Kopien skrives foerst naar filen er trygt lagret, saa en av dem alltid er hel. */
	static bool Write(const FString& Slot, const FWallet& Wallet, int32 WrittenVersion = CurrentVersion);
	static FString GetBackup(const FString& Slot) { return Slot + TEXT("_Backup"); }
	static FString GetUnreadable(const FString& Slot) { return Slot + TEXT("_Unreadable"); }
	static FString GetNewer(const FString& Slot, int32 Version) { return FString::Printf(TEXT("%s_Version%d"), *Slot, Version); }
};
