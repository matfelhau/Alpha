#pragma once

#include "CoreMinimal.h"
#include "ProgressSaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WalletSim.h"
#include "HordeProgress.generated.h"

/** Lommeboken mens spillet er aapent. Lagrer etter hver endring. */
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

	const FWallet& GetWallet() const { return Progress.Wallet; }
	/** Gjelder foerst naar det er lagret. false uten aa endre noe hvis det ikke gaar. */
	bool Buy(EShopItem Item);
	bool Exchange(int32 Amount);
	const FSummonBook& GetSummons() const { return Progress.Summons; }
	FSummonSaving GetSaving() const;
	/** Tom uten aa betale noe hvis det ikke gaar, eller ikke kan lagres. */
	TArray<FSummonResult> Summon(ESummonBanner Banner, int32 Count);
	bool SetSummonTarget(ESummonBanner Banner, FName Target);
	bool BuyFourStar(FName Weapon);
	bool Temper(FName Weapon);
	const FTalentBook& GetTalents() const { return Progress.Talents; }
	/** Betaler med Embers. Merkes fra neste runde. */
	bool UpgradeTalent(FName Figure, int32 Talent);
	/** Siste forsoek paa aa lagre gikk ikke. Spilleren skal faa vite det. */
	bool HasSaveFailed() const { return bSaveFailed; }

	/** Kortene runden skal starte med. */
	const TArray<EHordeUpgrade>& BeginRun();
	/** Factor er det Danger Level ganger premien med. Gir Starlight for runden og bruker opp det den startet med. Kan det ikke lagres naa, beholdes det og lagres sammen med neste endring. */
	void EndRun(float Seconds, float Factor = 1.f);
	/** Starlight fra den siste runden. */
	int32 GetLastReward() const { return LastReward; }

	/** Eksempeltall til bilder. Etter dette lagres ingenting. */
	void ShowSample();

private:
	/** Lagrer Next, og lar den gjelde bare hvis det gikk. */
	bool Commit(const FProgress& Next);
	bool Save(const FProgress& Next);

	TOptional<FProgressStore> Store;
	FProgress Progress;
	TArray<EHordeUpgrade> RunBoons;
	int32 LastReward = 0;
	bool bSaveFailed = false;
};
