#pragma once

#include "CoreMinimal.h"
#include "../Fiender/EnemyKinds.h"
#include "Math/RandomStream.h"

/** Det et oppdrag i runden teller. Alt begynner paa null hver runde. */
enum class ERunQuest : uint8
{
	/** En bestemt fiende, eller alle naar Kind er Count. */
	Kills,
	Bosses,
	Level,
	/** Hele sekunder. */
	Survive,
	/** Hele sekunder uten aa miste liv. */
	Unhurt,
	/** Ringer spilleren har kommet seg ut av. */
	Rings
};

/** Et oppdrag i tabellen. */
struct FRunQuest
{
	ERunQuest Measure = ERunQuest::Kills;
	int32 Target = 1;
	int32 Starlight = 0;
	EHordeKind Kind = EHordeKind::Count;
};

/** Det oppdragene trenger aa vite om runden. */
struct FRunQuestFacts
{
	float Seconds = 0.f;
	int32 KillsByKind[EnemyKinds::Num] = {};
	int32 Level = 1;
	/** Fra FRunQuestWatch. */
	float Unhurt = 0.f;
	int32 Rings = 0;
};

/** Ser det som ikke telles andre steder: hvor lenge siden spilleren mistet liv, og ringene. */
class HORDESPILL_API FRunQuestWatch
{
public:
	/** Saa lenge etter at ringen kom, regnes det som aa komme seg ut av den. */
	static constexpr float RingSeconds = 20.f;

	void Reset() { *this = FRunQuestWatch(); }
	/** Place er i cm, og bRing er sann mens en ring slipper inn. */
	void Update(float Seconds, const FVector2f& Place, float Health, bool bRing);

	float GetUnhurt() const { return Now - HurtAt; }
	int32 GetRings() const { return Rings; }

private:
	float Now = 0.f;
	float HurtAt = 0.f;
	float LastHealth = 0.f;
	FVector2f Middle = FVector2f(0.f, 0.f);
	float RingAt = 0.f;
	int32 Rings = 0;
	bool bWasRing = false;
	bool bInside = false;
};

/** Run Quests: tre smaa oppdrag som er nye hver runde. Ren C++. */
class HORDESPILL_API FRunQuests
{
public:
	static constexpr int32 Num = 3;
	/** Saa lenge vises beloenningen etter at et oppdrag er loest. */
	static constexpr float RewardSeconds = 4.f;

	struct FRow
	{
		const FRunQuest* Quest = nullptr;
		int32 Value = 0;
		bool bDone = false;
		/** Sekunder siden det ble loest. */
		float DoneTime = 0.f;

		float GetProgress() const { return Quest ? FMath::Clamp(static_cast<float>(Value) / Quest->Target, 0.f, 1.f) : 0.f; }
	};

	/** Et oppdrag trekkes fra hver gruppe, saa de tre aldri ber om det samme. Tall og beloenninger er forslag. */
	static TConstArrayView<FRunQuest> GetGroup(int32 Group);

	/** Trekker tre nye. Ingen er den samme som i forrige runde. */
	void Start(int32 Seed);
	void Stop();
	/** Starlight for oppdragene som ble loest naa. Et loest oppdrag gir aldri noe igjen. */
	int32 Update(float DeltaSeconds, const FRunQuestFacts& Facts);

	bool IsStarted() const { return Rows[0].Quest != nullptr; }
	const FRow& GetRow(int32 Index) const { return Rows[Index]; }
	static int32 GetValue(const FRunQuest& Quest, const FRunQuestFacts& Facts);

private:
	FRow Rows[Num];
	int32 Picked[Num] = { INDEX_NONE, INDEX_NONE, INDEX_NONE };
};
