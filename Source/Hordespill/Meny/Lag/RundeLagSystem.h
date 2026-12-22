#pragma once

#include "CoreMinimal.h"
#include "LagRegler.h"
#include "StortDrag.h"
#include "Subsystems/WorldSubsystem.h"
#include "RundeLagSystem.generated.h"

class AHordeGameMode;
class UTexture2D;
struct FRundeLagVisning;

/** Regner ut det som vises av delene i LagTegning.cpp. Leser runden, og endrer ingenting i den bortsett fra pausen under nedtellingen. */
UCLASS()
class HORDESPILL_API URundeLagSystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static URundeLagSystem* Get(const UObject* WorldContext);

	/** Runden staar stille til nedtellingen er ferdig. */
	bool IsCountingDown() const { return Countdown.IsRunning(); }
	/** Den lengste rekken i runden. */
	int32 GetBestStreak() const { return Streak.GetBest(); }
	/** null de foerste rutene. */
	TSharedPtr<const FRundeLagVisning> GetView() const { return View; }
	/** Noe er plukket opp. EXP, liv og kister leses her fra foer. */
	void NotifyPickup(EPlukk Kind, int32 Amount) { Pickups.Add(Kind, Amount); }

	virtual void Tick(float DeltaSeconds) override;
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void SetUp();
	void StartRun();
	void TickCountdown(const AHordeGameMode& GameMode, float DeltaSeconds);
	void ReadPickups(const AHordeGameMode& GameMode, float DeltaSeconds);
	void ReadMap(const AHordeGameMode& GameMode, float DeltaSeconds);
	void ReadLine(const AHordeGameMode& GameMode);

	/** Bilder til tegningen. Portrettene ligger utenfor git. */
	UPROPERTY() TObjectPtr<UTexture2D> White;
	UPROPERTY() TObjectPtr<UTexture2D> Portrait;
	FName PortraitOf;

	TSharedPtr<FRundeLagVisning> View;
	FDrapsrekke Streak;
	FNedtelling Countdown;
	FPlukkliste Pickups;
	FStortDrag Pull;
	FReplikkstyring Voice;

	float LastRunTime = 0.f;
	int32 LastLevel = 1;
	int32 LastExp = 0;
	float LastHealth = -1.f;
	int32 LastChests = 0;
	/** Liv under ett helt poeng, til neste rute. */
	float Healed = 0.f;
	float MapAge = 1000.f;
	bool bBossWarned = false;
	bool bBossAlive = false;
	bool bWasLow = false;
};
