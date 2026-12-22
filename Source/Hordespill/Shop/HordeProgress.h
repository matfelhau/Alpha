#pragma once

#include "CoreMinimal.h"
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

	const FWallet& GetWallet() const { return Wallet; }
	bool Buy(EShopItem Item);
	bool Exchange(int32 Amount);

	/** Kortene runden skal starte med. */
	const TArray<EHordeUpgrade>& BeginRun();
	/** Gir Starlight for runden og bruker opp det den startet med. */
	void EndRun(float Seconds);
	/** Starlight fra den siste runden. */
	int32 GetLastReward() const { return LastReward; }

	/** Eksempeltall til bilder. Etter dette lagres ingenting. */
	void ShowSample();

private:
	void Save() const;

	FWallet Wallet;
	TArray<EHordeUpgrade> RunBoons;
	int32 LastReward = 0;
	bool bSaving = true;
};
