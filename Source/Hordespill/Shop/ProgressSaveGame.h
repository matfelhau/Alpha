#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "../Challenges/ChallengeSim.h"
#include "../Story/StoryBook.h"
#include "../Summon/SummonSim.h"
#include "../Talents/TalentSim.h"
#include "WalletSim.h"
#include "ProgressSaveGame.generated.h"

/** Filene i Saved/SaveGames. Testene bytter den ut med en som kan feile. */
class HORDESPILL_API FProgressDisk
{
public:
	virtual ~FProgressDisk() = default;
	virtual bool Exists(const FString& Slot) const;
	virtual bool Load(TArray<uint8>& Bytes, const FString& Slot) const;
	virtual bool Save(const TArray<uint8>& Bytes, const FString& Slot);
};

/** Alt spilleren beholder mellom rundene. */
struct FProgress
{
	FWallet Wallet;
	FSummonBook Summons;
	FTalentBook Talents;
	FStoryBook Story;
	FChallenges Challenges;
	TArray<FName> PaidGoals;
};

/** Framgangen spilleren beholder mellom rundene, slik den ligger i filen. */
UCLASS()
class HORDESPILL_API UProgressSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static constexpr int32 CurrentVersion = 3;
	/** Den foerste med historien. */
	static constexpr int32 FirstStory = 3;

	/** Okes naar innholdet endres slik at en eldre utgave av spillet ikke forstaar det. */
	UPROPERTY() int32 Version = 0;
	UPROPERTY() FWallet Wallet;
	/** Tom i filer fra foer Summon fantes. */
	UPROPERTY() FSummonBook Summons;
	/** Fra versjon 2. Tom i eldre filer. */
	UPROPERTY() FTalentBook Talents;
	/** Fra versjon 3. Tom i eldre filer. */
	UPROPERTY() FStoryBook Story;
	/** Reglene spilleren sist valgte. En eldre utgave glemmer dem bare, saa versjonen er den samme. */
	UPROPERTY() FChallenges Challenges;
	/** Kvitteringer for maalene. En eldre utgave glemmer dem bare, og da gjelder kryssene i Home.json, saa versjonen er den samme. */
	UPROPERTY() TArray<FName> PaidGoals;

	static FString GetBackup(const FString& Slot) { return Slot + TEXT("_Backup"); }
	static FString GetUnreadable(const FString& Slot) { return Slot + TEXT("_Unreadable"); }
	static FString GetNewer(const FString& Slot, int32 Version) { return FString::Printf(TEXT("%s_Version%d"), *Slot, Version); }
};

/** Leser og skriver framgangen. */
class HORDESPILL_API FProgressStore
{
public:
	explicit FProgressStore(const FString& InSlot, TSharedRef<FProgressDisk> InDisk = MakeShared<FProgressDisk>()) : Slot(InSlot), Disk(InDisk) {}

	/** Leser filen, eller kopien hvis filen er oedelagt. Uten noen av dem er alt tomt. */
	FProgress Read();
	/**
	 * Kopien skrives foerst naar filen er trygt lagret, saa en av dem alltid er hel.
	 * En fil som ikke kan leses, og en fra en nyere utgave av spillet, skal vaere tatt vare paa foerst. Gaar ikke det, skrives ingenting, og svaret er false.
	 */
	bool Write(const FProgress& Progress, int32 Version = UProgressSaveGame::CurrentVersion);

	/** Historien ligger i en kopi som ikke kan leses ennaa. Da skrives ingenting. */
	bool IsWaiting() const { return bWaiting; }
	/** En eldre utgave av spillet skriver filen uten historien. Da hentes den fra kopien den tok foerst. false naar kopien fortsatt er laast. */
	bool Recover(FProgress& Progress);

private:
	struct FCopy
	{
		FString From;
		FString To;
	};

	/** bLocked settes naar filen finnes, men ikke kan leses akkurat naa. */
	UProgressSaveGame* Load(const FString& From, bool* bLocked = nullptr) const;
	/** Proever kopiene som mangler. true naar alle er lagret. */
	bool KeepCopies();

	FString Slot;
	TSharedRef<FProgressDisk> Disk;
	TArray<FCopy> Missing;
	bool bWaiting = false;
};
