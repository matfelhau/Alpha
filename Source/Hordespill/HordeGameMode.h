#pragma once

#include "CoreMinimal.h"
#include "BeatClock.h"
#include "Fiender/TrainingSim.h"
#include "GameFramework/GameModeBase.h"
#include "Meny/RundeLogg.h"
#include "Math/RandomStream.h"
#include "Records/CardWorth.h"
#include "Records/RunCounter.h"
#include "Upgrades/UpgradeSim.h"
#include "HordeGameMode.generated.h"

class AIldriPawn;
class AAbilityManager;
class AHordeManager;
class AChordManager;
class AFireballManager;
class AGardenManager;
class ABlazeManager;
class APetalManager;
class ARainManager;
class ANightManager;
class AInkManager;
class APickupManager;
class ASlashManager;
class AMeadowManager;
class ATeamManager;
class AMenyActor;
class UHordeUpgrades;

/** Setter sammen arena, spiller, horde og ildkuler, og styrer en runde. */
UCLASS()
class HORDESPILL_API AHordeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AHordeGameMode();
	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static AHordeGameMode* Get(const UObject* WorldContext);

	/** Kan vaere null de foerste rutene. */
	AIldriPawn* GetIldri() const;
	AActor* GetArena() const { return Arena; }
	AHordeManager* GetHorde() const { return Horde; }
	AFireballManager* GetFireballs() const { return Fireballs; }
	AChordManager* GetChords() const { return Chords; }
	ASlashManager* GetSlashes() const { return Slashes; }
	APickupManager* GetPickups() const { return Pickups; }
	AAbilityManager* GetAbilities() const { return Abilities; }
	/** -HordeBench: fartsmaalingen er i gang. */
	bool IsBenchmark() const { return BenchCounts.Num() > 0; }
	/** Gresset som svarer paa elementet. Kan vaere null de foerste rutene. */
	AMeadowManager* GetMeadow() const { return Meadow; }
	AGardenManager* GetGarden() const { return Garden; }
	ABlazeManager* GetBlaze() const { return Blaze; }
	APetalManager* GetPetals() const { return Petals; }
	ARainManager* GetRain() const { return Rain; }
	ANightManager* GetNight() const { return Night; }
	AInkManager* GetInk() const { return Ink; }
	ATeamManager* GetTeam() const { return Team; }
	/** Alt som hoerer til runden, bortsett fra spilleren. Menyene skjuler og stopper det. */
	TArray<AActor*> GetRunActors() const;
	/** Powerup-kortene i denne runden. Null foer StartPlay. */
	UHordeUpgrades* GetUpgrades() const { return Upgrades; }
	/** Det spillerens oppgraderinger gir. Fart, liv, plukking og alle angrep leser herfra. */
	const FUpgradeFactors& GetFactors() const;
	/** Kalles en gang naar et angrep slaar. Svaret er faktoren paa skaden, og over 1 naar det er kritisk. */
	float RollCrit();
	/** Spilleren gikk opp saa mange nivaaer, og faar like mange valg. */
	void NotifyLevelsGained(int32 Levels);
	/** Takten i spillet, felles for angrep og musikk. */
	const FBeatClock& GetBeat() const { return Beat; }

	/** Sekunder i denne runden, stopper ved doed. */
	float GetRunTime() const { return RunTime; }
	bool IsRunOver() const { return bRunOver; }
	/** Drapene over tid, bossene og kortene i runden. */
	const FRundeLogg& GetRunLog() const { return RunLog; }
	FRundeLogg& GetRunLog() { return RunLog; }
	/** Teller til statistikken. */
	FRunCounter& GetCounter() { return Counter; }
	/** Null i automatiske kjoeringer. */
	AMenyActor* GetMenu() const { return Menu; }
	/** Esc under runden. */
	void OpenPauseMenu();
	/** Kalles av AIldriPawn naar livet naar 0. */
	void NotifyPlayerDied();
	/** Spilleren avslutter runden selv fra pausen. Alt som er tjent, beholdes, og resultatet vises som ellers. */
	void EndRunEarly();
	/** Runden ble avsluttet av spilleren, saa ingenting drepte figuren. */
	bool HasEndedEarly() const { return bEndedEarly; }
	/** Starlight runden gir hvis den slutter naa. */
	int32 GetReward() const;
	/** Hvor mye mer Starlight runden gir enn tiden alene. Det samme for det som vises foer runden avsluttes, og det som betales. */
	float GetRewardFactor() const;
	/** Umiddelbar omstart uten aa laste kartet paa nytt. */
	void RestartRun();
	/** Gir figuren boons, vaapen og fullt liv. Kalles ogsaa naar runden startes fra menyen, for de kan vaere kjoept eller byttet der. */
	void PreparePlayer();

	/** Oppsettet paa Training Ground, eller null i en vanlig runde. Der doer man ikke, og ingenting skal lagres eller telle som rekord. */
	const FTrainingSetup* GetTraining() const { return bTraining ? &Training : nullptr; }
	/** Det som sist ble valgt, ogsaa naar runden er vanlig. */
	const FTrainingSetup& GetLastTraining() const { return Training; }
	/** Gjelder fra neste RestartRun. */
	void SetTraining(const FTrainingSetup& Setup) { Training = Setup; bTraining = true; }
	void EndTraining() { bTraining = false; }

private:
	/** Gir Starlight for runden, en gang. Automatiske kjoeringer gir ingenting. */
	void RewardRun();
	/** Skaden spilleren har gjort i runden. Det horden faar av bossen, er ikke med. */
	double GetPlayerDamage() const;
	/** Skaden hvert kort har staatt for, foelges mens den gjoeres. */
	void CountCards();
	/** Hva spilleren og hjelperne bidro med. */
	void CountTeam(struct FRunRecord& Run) const;
	/** Skaden etter angrep og element. */
	void CountDamage(struct FRunRecord& Run) const;
	void TickBenchmark(float DeltaSeconds);
	void TickScreenshots();
	/** Pause til vinduet har fokus, saa runden aldri gaar uten at tastene virker. */
	void TickFocus();

	UPROPERTY() TObjectPtr<AActor> Arena;
	UPROPERTY() TObjectPtr<AHordeManager> Horde;
	UPROPERTY() TObjectPtr<AFireballManager> Fireballs;
	UPROPERTY() TObjectPtr<AChordManager> Chords;
	UPROPERTY() TObjectPtr<ASlashManager> Slashes;
	UPROPERTY() TObjectPtr<AAbilityManager> Abilities;
	UPROPERTY() TObjectPtr<AMeadowManager> Meadow;
	UPROPERTY() TObjectPtr<AGardenManager> Garden;
	UPROPERTY() TObjectPtr<ABlazeManager> Blaze;
	UPROPERTY() TObjectPtr<APetalManager> Petals;
	UPROPERTY() TObjectPtr<ARainManager> Rain;
	UPROPERTY() TObjectPtr<ANightManager> Night;
	UPROPERTY() TObjectPtr<AInkManager> Ink;
	UPROPERTY() TObjectPtr<ATeamManager> Team;
	UPROPERTY() TObjectPtr<APickupManager> Pickups;
	UPROPERTY() TObjectPtr<AMenyActor> Menu;
	UPROPERTY() TObjectPtr<UHordeUpgrades> Upgrades;

	FBeatClock Beat;
	float RunTime = 0.f;
	FRundeLogg RunLog;
	FRunCounter Counter;
	FCardWorth CardWorth;
	bool bRunOver = false;
	bool bEndedEarly = false;
	bool bRewarded = false;
	FTrainingSetup Training;
	bool bTraining = false;
	/** Hva denne runden startet som. Menyen avslutter treningen foer runden nullstilles. */
	bool bRunIsTraining = false;

	TArray<int32> BenchCounts;
	int32 BenchIndex = -1;
	float BenchTime = 0.f;
	TArray<float> BenchFrames;

	FRandomStream CritRandom;
	TArray<float> ShotTimes;
	float ShotClock = 0.f;
	bool bQuitAfterShots = false;
	bool bFlagsApplied = false;
	bool bPauseWithoutFocus = true;
	bool bLogMovement = false;
	float MovementLogTime = 0.f;
};
