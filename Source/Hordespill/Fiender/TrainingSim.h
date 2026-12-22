#pragma once

#include "CoreMinimal.h"
#include "EnemyKinds.h"
#include "Math/RandomStream.h"

class FHordeSim;

/** Det man velger paa Training Ground. */
struct FTrainingSetup
{
	enum class ERow : uint8 { Enemy, Count, Boss, Level, Num };
	static constexpr int32 NumRows = static_cast<int32>(ERow::Num);

	EHordeKind Enemy = EHordeKind::Gloamling;
	/** Oensket antall. Sjeldne typer har et tak, se GetCount. */
	int32 Count = 40;
	/** Count er ingen. */
	EHordeKind Boss = EHordeKind::Count;
	int32 Level = 10;

	/** Hvor mange det faktisk blir av typen. */
	int32 GetCount() const { return FMath::Min(Count, EnemyKinds::Get(Enemy).MaxAlive); }
	/** Et steg fram eller tilbake. Typene gaar rundt, tallene stopper i endene. */
	void Change(ERow Row, int32 Step);
};

/** Skaden per sekund over de siste sekundene. */
class FDamageRate
{
public:
	static constexpr float Window = 5.f;

	void Reset() { *this = FDamageRate(); }
	/** Total er all skade siden runden startet. */
	void Step(float DeltaSeconds, double Total);
	float Get() const;

private:
	static constexpr int32 Num = 20;
	static constexpr float Length = Window / Num;
	float Parts[Num] = {};
	int32 Now = 0;
	float Age = 0.f;
	/** Sekunder siden foerste treff, saa tallet er riktig ogsaa i starten. */
	float Since = 0.f;
	double Last = 0.0;
};

/** Holder flokken paa Training Ground like stor. De som faller, kommer tilbake litt unna. Ren C++. */
class FTrainingSim
{
public:
	static constexpr float NearDistance = 800.f;
	static constexpr float FarDistance = 1200.f;
	/** Hele flokken er tilbake etter saa lenge. */
	static constexpr float RefillTime = 2.f;

	void Reset(const FTrainingSetup& InSetup, int32 Seed);
	void Step(float DeltaSeconds, const FVector2f& Player, FHordeSim& Sim);
	float GetDamagePerSecond() const { return Rate.Get(); }

private:
	FVector2f PickPoint(const FVector2f& Player);

	FTrainingSetup Setup;
	FRandomStream Random;
	FDamageRate Rate;
	bool bFilled = false;
	float Due = 0.f;
};
