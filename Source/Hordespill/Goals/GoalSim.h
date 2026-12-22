#pragma once

#include "CoreMinimal.h"
#include "../Fiender/EnemyKinds.h"
#include "GoalSim.generated.h"

/** Det et maal teller. */
enum class EGoalMeasure : uint8
{
	Kills,
	/** Hele sekunder i en runde. */
	LongestRun,
	Runs,
	Bosses,
	/** Ulike bosser slaatt i samme runde. */
	BossKindsInRun,
	/** En bestemt fiende, i alt eller i en runde. */
	KindKills,
	KindInRun,
	/** Fiender som ble til blomster. */
	Flowers
};

/** Et maal i tabellen. */
struct FGoal
{
	/** Lagret paa disk, saa det kan ikke byttes. */
	const TCHAR* Id = TEXT("");
	EGoalMeasure Measure = EGoalMeasure::Kills;
	int32 Target = 1;
	/** Starlight for aa naa det. */
	int32 Starlight = 0;
	/** Bare for KindKills og KindInRun. */
	EHordeKind Kind = EHordeKind::Count;

	/** Maal i samme serie teller det samme, og bare det neste vises. */
	bool IsSameSeries(const FGoal& Other) const { return Measure == Other.Measure && Kind == Other.Kind; }
	/** Begynner paa null hver runde. */
	bool IsPerRun() const { return Measure == EGoalMeasure::LongestRun || Measure == EGoalMeasure::BossKindsInRun || Measure == EGoalMeasure::KindInRun; }
};

/** Det maalene trenger aa vite om runden som er i gang, eller nettopp er over. */
struct FGoalRun
{
	float Seconds = 0.f;
	int32 KillsByKind[EnemyKinds::Num] = {};
	int32 Flowers = 0;
};

/** Alt som er oppnaadd foer runden. Kommer fra rekordene og FGoalBook. */
struct FGoalFacts
{
	int32 Runs = 0;
	float LongestRun = 0.f;
	int32 KillsByKind[EnemyKinds::Num] = {};
	int32 MostInRun[EnemyKinds::Num] = {};
	int32 BossKindsInRun = 0;
	int32 Flowers = 0;
};

enum class EGoalState : uint8
{
	Open,
	/** Naadd, og beloenningen venter. */
	Ready,
	Claimed
};

/** Det spilleren har gjort med maalene. Navnene paa feltene er lagret paa disk, saa de kan ikke byttes. */
USTRUCT()
struct HORDESPILL_API FGoalBook
{
	GENERATED_BODY()

	/** Maalene beloenningen er hentet for. */
	UPROPERTY() TArray<FName> Claimed;
	/** Maalet som vises under runden. None = ingen. */
	UPROPERTY() FName Pinned;
	/** Det rekordene ikke har. */
	UPROPERTY() int32 BossKindsInRun = 0;
	UPROPERTY() int32 Flowers = 0;

	/** Foerer inn en runde som er over. */
	void Add(const FGoalRun& Run);
	/** Fester maalet, eller loesner det hvis det alt er festet. false uten aa endre noe hvis det er ukjent eller hentet. */
	bool TogglePin(FName Id);
	/** Oedelagte tall fra disk skal ikke gi minus eller for mye. Maal som ikke finnes lenger, beholdes i Claimed. */
	void Limit();
};

/** Et maal slik det staar naa. */
struct FGoalStatus
{
	const FGoal* Goal = nullptr;
	int32 Value = 0;
	EGoalState State = EGoalState::Open;
	bool bPinned = false;

	/** 0..1 */
	float GetProgress() const { return Goal ? FMath::Clamp(static_cast<float>(Value) / Goal->Target, 0.f, 1.f) : 0.f; }
};

namespace GoalRules
{
	inline constexpr int32 MaxAmount = 999999999;

	/** Alle maalene. Serier staar samlet, med det laveste foerst. Tall og beloenninger er forslag og kan endres fritt. */
	HORDESPILL_API TConstArrayView<FGoal> GetGoals();
	/** null for ukjent navn. */
	HORDESPILL_API const FGoal* Find(FName Id);
	/** Uten Run: det beste eller samlede til naa. Med Run: medregnet runden, og bare den for maal som begynner paa null. */
	HORDESPILL_API int32 GetValue(const FGoal& Goal, const FGoalFacts& Facts, const FGoalRun* Run = nullptr);
	HORDESPILL_API FGoalStatus GetStatus(const FGoal& Goal, const FGoalFacts& Facts, const FGoalBook& Book);
	/** Ett maal fra hver serie: det foerste som ikke er hentet, ellers det siste. Klare foerst og hentede sist. */
	HORDESPILL_API TArray<FGoalStatus> GetMilestones(const FGoalFacts& Facts, const FGoalBook& Book);
	/** Krysser av maalet og gir Starlight-beloenningen. 0 uten aa endre noe hvis det ikke er klart. */
	HORDESPILL_API int32 Claim(FName Id, const FGoalFacts& Facts, FGoalBook& Book);
}

/** Det festede maalet gjennom en runde. */
class HORDESPILL_API FGoalQuest
{
public:
	/** Saa lenge staar meldingen naar maalet er naadd. */
	static constexpr float DoneSeconds = 4.f;
	static constexpr float FadeSeconds = 0.5f;

	/** Et maal som alt er naadd, vises ikke. */
	void Start(const FGoalFacts& InFacts, const FGoalBook& Book);
	void Stop() { Goal = nullptr; }
	/** true i det oeyeblikket maalet naas. */
	bool Update(float DeltaSeconds, const FGoalRun& Run);

	const FGoal* GetGoal() const { return Goal; }
	int32 GetValue() const { return Value; }
	bool IsDone() const { return bDone; }
	/** Hvor synlig det er, 0..1. */
	float GetShown() const;

private:
	const FGoal* Goal = nullptr;
	FGoalFacts Facts;
	int32 Value = 0;
	bool bDone = false;
	float DoneTime = 0.f;
};
