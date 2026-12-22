#pragma once

#include "CoreMinimal.h"
#include "../Records/StatSaveGame.h"
#include "../Records/Unlocks.h"
#include "../Story/RushResult.h"
#include "../Story/StoryResult.h"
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

	const FWallet& GetWallet() const { return Progress.Wallet; }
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
	/** Starlight for et maal, og kvitteringen i samme fil. Et maal betales bare en gang. false uten aa endre noe hvis det ikke kan lagres. */
	bool GrantGoal(FName Goal, int32 Starlight);
	/** Maalene det er betalt for. */
	const TArray<FName>& GetPaidGoals() const { return Progress.PaidGoals; }
	const FSummonBook& GetSummons() const { return Progress.Summons; }
	FSummonSaving GetSaving() const;
	/** Tom uten aa betale noe hvis det ikke gaar, eller ikke kan lagres. */
	TArray<FSummonResult> Summon(ESummonBanner Banner, int32 Count);
	/** En figur utenom trekk, bare en gang for hver. Tom hvis hun alt er gitt, ikke finnes, eller det ikke kan lagres. Da kan det proeves igjen. */
	TOptional<FSummonResult> GiveCharacter(FName Character);
	bool SetSummonTarget(ESummonBanner Banner, FName Target);
	bool BuyFourStar(FName Weapon);
	bool Temper(FName Weapon);
	/** Stjernene og kapitlene. */
	const FStoryBook& GetStory() const { return Progress.Story; }
	/** Foerer inn en klart runde i historien og gir belonningen for kapitlet. Kan det ikke lagres naa, beholdes det og lagres sammen med neste endring. */
	void FinishStory(FStoryResult& Result);
	/** Bossene spilleren har moett, i den faste rekkefoelgen. */
	TArray<EHordeKind> GetRushBosses() const;
	/** Boss Rush aapnes naar begge bossene fra de vanlige rundene er slaatt. Kapittel 2 skal overta naar det finnes. */
	bool IsRushOpen() const;
	/** Foerer tidene inn i rekordene, ogsaa naar ikke alle ble slaatt. Kan det ikke lagres naa, lagres det sammen med neste endring. */
	void FinishRush(FRushResult& Result, FName Character);
	const FTalentBook& GetTalents() const { return Progress.Talents; }
	/** Betaler med Embers. Merkes fra neste runde. */
	bool UpgradeTalent(FName Figure, int32 Talent);
	/** Reglene spilleren har valgt til Endless. Runden bruker AHordeGameMode::GetChallenges. */
	const FChallenges& GetChallenges() const { return Progress.Challenges; }
	/** false uten aa endre noe hvis valget ikke kan lagres. */
	bool SetChallenge(EChallenge Rule, bool bOn);
	/** Siste forsoek paa aa lagre gikk ikke. Spilleren skal faa vite det. */
	bool HasSaveFailed() const { return bSaveFailed || bHistoryFailed; }

	/** Starlight for noe som er klart i runden. Utbetales i EndRun, saa ingenting lagres midt i kampen. */
	void AddRunBonus(int32 Starlight) { RunBonus += FMath::Max(Starlight, 0); }

	/** Kortene runden skal starte med. */
	const TArray<EHordeUpgrade>& BeginRun();
	/** Factor er det Danger Level og reglene ganger premien med. Foerer runden inn i statistikken, gir Starlight for den og bruker opp det den startet med. Kan det ikke lagres naa, beholdes det og lagres sammen med neste endring. */
	void EndRun(const FRunRecord& Run, float Factor = 1.f);
	/** Starlight for tiden i den siste runden. */
	int32 GetLastReward() const { return LastReward; }
	/** Det AddRunBonus har samlet i runden som er i gang. */
	int32 GetRunBonus() const { return RunBonus; }
	/** Starlight fra AddRunBonus i den siste runden. Kommer i tillegg til GetLastReward. */
	int32 GetLastBonus() const { return LastBonus; }

	/** Eksempeltall til bilder. Etter dette lagres ingenting. */
	void ShowSample();

private:
	/** Figurene fra kapitlene som er ferdige, hvis noen mangler. */
	void GiveStoryFigures();
	/** Lagrer Next, og lar den gjelde bare hvis det gikk. */
	bool Commit(const FProgress& Next);
	bool Save(const FProgress& Next);
	/** Lagrer det som alt gjelder. Mangler historien fra en laast kopi, hentes den foerst. */
	void SaveProgress();
	/** Skriver hele historikken, saa et nytt forsoek aldri teller en runde to ganger. */
	void SaveHistory();
	/** Proever det som ikke lot seg lagre sist, en gang til. */
	void Retry();

	TOptional<FProgressStore> Store;
	FProgress Progress;
	/** Har sin egen fil, se UStatSaveGame. */
	TOptional<FStatStore> HistoryStore;
	FRunHistory History;
	float BestBeforeRun = 0.f;
	TArray<EHordeUpgrade> RunBoons;
	int32 LastReward = 0;
	int32 LastBonus = 0;
	int32 RunBonus = 0;
	TArray<FUnlock> LastUnlocks;
	bool bLastCounted = false;
	bool bSaveFailed = false;
	bool bHistoryFailed = false;
};
