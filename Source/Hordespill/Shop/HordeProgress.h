#pragma once

#include "CoreMinimal.h"
#include "../Records/StatSaveGame.h"
#include "../Records/Unlocks.h"
#include "ProgressSaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WalletSim.h"
#include "HordeProgress.generated.h"

/** Lommeboken og statistikken mens spillet er aapent. Lagrer etter hver endring. */
UCLASS()
class HORDESPILL_API UHordeProgress : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UHordeProgress* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	/** Leser framgangen herfra, og lagrer den her etterpaa. */
	void Open(const FProgressStore& InStore);
	/** Det samme for statistikken. */
	void OpenHistory(const FStatStore& InStore);

	const FWallet& GetWallet() const { return Wallet; }
	const FRecordBook& GetRecords() const { return History.Records; }
	/** Den detaljerte statistikken: kortene, summene, rekordene per runde og de siste rundene. */
	const FStatBook& GetStats() const { return History.Stats; }
	/** Plassen til runden som nettopp var over, i GetStats().Past. INDEX_NONE naar den ikke talte, eller en ny er i gang. */
	int32 GetLastRun() const { return bLastCounted ? History.Stats.Past.Num() - 1 : INDEX_NONE; }
	/** Lengste runde i sekunder da denne runden startet. 0 = ingen rekord. EndRun endrer den ikke. */
	float GetBestBeforeRun() const { return BestBeforeRun; }
	/** Det den siste runden ga for foerste gang. */
	const TArray<FUnlock>& GetLastUnlocks() const { return LastUnlocks; }
	/** Gjelder foerst naar det er lagret. false uten aa endre noe hvis det ikke gaar. */
	bool Buy(EShopItem Item);
	bool Exchange(int32 Amount);
	/** Siste forsoek paa aa lagre gikk ikke. Spilleren skal faa vite det. */
	bool HasSaveFailed() const { return bSaveFailed || bHistoryFailed; }

	/** Kortene runden skal starte med. */
	const TArray<EHordeUpgrade>& BeginRun();
	/** Foerer runden inn i statistikken, gir Starlight for den og bruker opp det den startet med. Kan det ikke lagres naa, beholdes det og lagres sammen med neste endring. */
	void EndRun(const FRunRecord& Run);
	/** Starlight fra den siste runden. */
	int32 GetLastReward() const { return LastReward; }

	/** Eksempeltall til bilder. Etter dette lagres ingenting. */
	void ShowSample();

private:
	/** Lagrer Next, og lar den gjelde bare hvis det gikk. */
	bool Commit(const FWallet& Next);
	bool Save(const FWallet& Next);
	/** Skriver hele historikken, saa et nytt forsoek aldri teller en runde to ganger. */
	void SaveHistory();
	/** Proever det som ikke lot seg lagre sist, en gang til. */
	void Retry();

	TOptional<FProgressStore> Store;
	FWallet Wallet;
	/** Har sin egen fil, se UStatSaveGame. */
	TOptional<FStatStore> HistoryStore;
	FRunHistory History;
	float BestBeforeRun = 0.f;
	TArray<EHordeUpgrade> RunBoons;
	int32 LastReward = 0;
	TArray<FUnlock> LastUnlocks;
	bool bLastCounted = false;
	bool bSaveFailed = false;
	bool bHistoryFailed = false;
};
