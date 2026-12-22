#pragma once

#include "CoreMinimal.h"
#include "../Fiender/EnemyKinds.h"
#include "../Meny/RundeLogg.h"

/** Boss Rush: bossene rett etter hverandre, uten horde. Pausene er forslag. */
namespace RushRules
{
	/** Sekunder til den foerste er her, og fra en boss faller til den neste er her. Tiden til bossene staar stille imens. */
	inline constexpr float First = 4.f;
	inline constexpr float Pause = 9.f;
	/** Sekunder fra en boss faller til kortvalget, saa seieren er vist foerst. */
	inline constexpr float CardDelay = 3.5f;
	/** Sekunder fra den siste bossen faller til resultatet. */
	inline constexpr float ClearedSeconds = 3.f;

	/** Alle bossene i spillet, i den faste rekkefoelgen. */
	HORDESPILL_API TArray<EHordeKind> GetBosses();
}

enum class ERushState : uint8
{
	/** Ikke Boss Rush. */
	None,
	Running,
	/** Alle er slaatt. Runden er over litt senere. */
	Cleared,
	Failed
};

struct FRushTime
{
	EHordeKind Boss = EHordeKind::Count;
	/** Saa lenge kampen har vart. 0 til bossen er kommet. */
	float Seconds = 0.f;
	bool bDefeated = false;
};

/** Framgangen i en Boss Rush. Ren C++. */
class HORDESPILL_API FRushSim
{
public:
	/** Uten bosser skjer ingenting. */
	void Start(const TArray<EHordeKind>& Bosses);
	void Stop() { *this = FRushSim(); }
	/** En gang per rute mens runden er i gang. Fights er kampene i runden saa langt. true den ene gangen runden skal avsluttes. */
	bool Step(float DeltaSeconds, const TArray<FRundeBosskamp>& Fights);
	/** true en gang for hver boss, unntatt den siste: spilleren skal velge ett av tre kort. OutBoss er den som falt. */
	bool TakeCard(EHordeKind& OutBoss);
	/** Spilleren falt. Gjoer ingenting naar alle er slaatt. */
	void Fail();

	bool IsActive() const { return State != ERushState::None; }
	ERushState GetState() const { return State; }
	bool IsCleared() const { return State == ERushState::Cleared; }
	/** Alle bossene i runden, i rekkefoelge, ogsaa de som ikke er kommet. */
	const TArray<FRushTime>& GetTimes() const { return Times; }
	int32 GetDone() const;
	int32 GetNeeded() const { return Times.Num(); }
	/** Kampene til sammen, uten pausene. Det er denne tiden som blir rekord. */
	float GetTotal() const;

private:
	TArray<FRushTime> Times;
	ERushState State = ERushState::None;
	/** Kortvalg som er gitt, og sekunder siden det neste ble tjent. */
	int32 Cards = 0;
	float CardAge = 0.f;
	/** Sekunder siden den siste falt. */
	float Since = 0.f;
	bool bEnded = false;
};
