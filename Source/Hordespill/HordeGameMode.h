#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HordeGameMode.generated.h"

class AIldriPawn;
class AHordeManager;
class AFireballManager;
class AArenaActor;

/** Setter sammen arena, spiller, horde og ildkuler, og styrer en runde. */
UCLASS()
class HORDESPILL_API AHordeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AHordeGameMode();
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	static AHordeGameMode* Get(const UObject* WorldContext);

	/** Kan vaere null de foerste rutene. */
	AIldriPawn* GetIldri() const;
	AHordeManager* GetHorde() const { return Horde; }
	AFireballManager* GetFireballs() const { return Fireballs; }

	/** Sekunder i denne runden, stopper ved doed. */
	float GetRunTime() const { return RunTime; }
	bool IsRunOver() const { return bRunOver; }
	/** Kalles av AIldriPawn naar livet naar 0. */
	void NotifyPlayerDied();
	/** Umiddelbar omstart uten aa laste kartet paa nytt. */
	void RestartRun();
	/** Bytter mellom kartene i ArenaLook.cpp uten aa roere runden. */
	void NextMapLook();

private:
	void TickBenchmark(float DeltaSeconds);
	void TickScreenshots();
	/** Pause til vinduet har fokus, saa runden aldri gaar uten at tastene virker. */
	void TickFocus();

	UPROPERTY() TObjectPtr<AArenaActor> Arena;
	UPROPERTY() TObjectPtr<AHordeManager> Horde;
	UPROPERTY() TObjectPtr<AFireballManager> Fireballs;

	float RunTime = 0.f;
	bool bRunOver = false;

	TArray<int32> BenchCounts;
	int32 BenchIndex = -1;
	float BenchTime = 0.f;
	TArray<float> BenchFrames;

	TArray<float> ShotTimes;
	float ShotClock = 0.f;
	bool bQuitAfterShots = false;
	bool bFlagsApplied = false;
	bool bPauseWithoutFocus = true;
	bool bLogMovement = false;
	float MovementLogTime = 0.f;
};
