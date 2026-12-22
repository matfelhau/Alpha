#pragma once

#include "CoreMinimal.h"
#include "RundeLag.h"
#include "Subsystems/WorldSubsystem.h"
#include "RundeLagSystem.generated.h"

class AHordeGameMode;
class SRundeLag;
class UTexture2D;
struct FRundeLagVisning;

/** Fyller og viser laget oppaa SRundeHud. Leser runden, og endrer ingenting i den bortsett fra pausen under nedtellingen. */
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
	/** Noe er plukket opp, f.eks. en kiste. EXP og liv leses av laget selv. */
	void NotifyPickup(EPlukk Kind, int32 Amount) { Pickups.Add(Kind, Amount); }

	virtual void Tick(float DeltaSeconds) override;
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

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
	TSharedPtr<SRundeLag> Widget;
	FDrapsrekke Streak;
	FNedtelling Countdown;
	FPlukkliste Pickups;
	FReplikkstyring Voice;

	bool bReady = false;
	float LastRunTime = 0.f;
	int32 LastLevel = 1;
	int32 LastExp = 0;
	float LastHealth = -1.f;
	/** Liv under ett helt poeng, til neste rute. */
	float Healed = 0.f;
	float MapAge = 1000.f;
	bool bBossWarned = false;
	bool bBossAlive = false;
	bool bWasLow = false;
};
