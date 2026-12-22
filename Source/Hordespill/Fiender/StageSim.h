#pragma once

#include "CoreMinimal.h"
#include "EnemyKinds.h"

/** Det horden har laert. Varer resten av runden. */
enum class EHordeStage : uint8
{
	MoreEnemies,
	TwoBosses,
	Faster,
	Count
};

/** Trinnene i Endless. Tallene er forslag. Danger Level oeker liv og skade, saa trinnene roerer aldri det. */
namespace StageRules
{
	inline constexpr float Period = 300.f;
	inline constexpr int32 Num = static_cast<int32>(EHordeStage::Count);
	/** Rutene paa skjermen. De siste er ikke bestemt, og vises tomme. */
	inline constexpr int32 NumShown = 5;
	inline constexpr float MoreEnemies = 1.35f;
	/** Fortsatt lett aa loepe fra den vanlige horden, og saa vidt mulig fra Skitters. */
	inline constexpr float Pace = 1.15f;
	inline constexpr float NoticeTime = 3.6f;

	/** Sekunder ut i runden. */
	inline constexpr float GetStart(int32 Stage) { return Period * static_cast<float>(Stage + 1); }
}

/** Hva en runde skal ha med. Uten endringer er det den vanlige, endeloese runden. */
struct FHordePlan
{
	/** Trinnene hvert femte minutt. */
	bool bStages = true;
	/** Bossene hvert tredje minutt. */
	bool bBosses = true;
	/** Uten de faste bossene: denne kommer en gang, saa mange sekunder ut i runden. Count gir ingen. */
	EHordeKind Boss = EHordeKind::Count;
	float BossTime = 5.f;
	/** false gir bare bossene: ingen horde, moenstre eller Danger Level. */
	bool bHorde = true;
	/** Uten de faste bossene: disse kommer etter hverandre i stedet for Boss. Den foerste kommer ved BossTime. */
	TArray<EHordeKind> Queue;
	/** Sekunder fra en i koeen faller til den neste er her. */
	float QueuePause = 9.f;
};

/** Hvilke trinn horden er kommet til. Ren C++. */
class FStageSim
{
public:
	/** Saa mange trinn gjelder fra starten av neste runde, til proever og bilder. */
	void SetStart(int32 Stages) { Start = FMath::Clamp(Stages, 0, StageRules::Num); }
	void Reset(bool bInOn = true);
	/** RunTime er sekunder ut i runden. bCanShow er usant mens noe annet fyller skjermen. Da venter beskjeden, men ikke trinnet. */
	void Step(float RunTime, bool bCanShow);

	bool Has(EHordeStage Stage) const { return static_cast<int32>(Stage) < Reached; }
	/** Hvor mange trinn som er naadd. */
	int32 GetReached() const { return Reached; }
	/** Ganges med den vanlige stroemmen av fiender. */
	float GetSpawnScale() const { return Has(EHordeStage::MoreEnemies) ? StageRules::MoreEnemies : 1.f; }
	/** Ganges med farten til horden. */
	float GetPace() const { return Has(EHordeStage::Faster) ? StageRules::Pace : 1.f; }
	/** Hvor synlig beskjeden om det siste trinnet er, 0..1. */
	float GetNotice() const;

private:
	int32 Start = 0;
	int32 Reached = 0;
	bool bOn = true;
	/** Det siste trinnet er ikke vist ennaa. */
	bool bWaiting = false;
	float Clock = 0.f;
	/** Naar beskjeden begynte. Negativ naar ingen vises. */
	float ShownAt = -1.f;
};
