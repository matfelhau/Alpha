#pragma once

#include "CoreMinimal.h"

/** Naar mye EXP kommer paa en gang, telles den opp i ett stort tall. Ren C++. */
class HORDESPILL_API FStortDrag
{
public:
	/** Uten en kiste maa det komme saa mye i ett drag, og nok til halvannet nivaa, for at tallet skal vises. */
	static constexpr int32 MinShown = 40;
	static constexpr float LevelShare = 1.5f;
	/** Saa lang pause mellom krystallene avslutter draget. */
	static constexpr float Gap = 0.35f;
	/** Lengre drag er bare vanlig plukking. */
	static constexpr float MaxGather = 2.5f;
	static constexpr float HoldSeconds = 1.1f;
	static constexpr float FadeSeconds = 0.4f;

	void Reset() { *this = FStortDrag(); }
	/** Gained er EXP i denne ruten, ToNext det nivaaet hun er paa trenger. bPulling: alt paa bakken suges inn, ogsaa i ruten der det siste kom. */
	void Update(float DeltaSeconds, int32 Gained, int32 ToNext, bool bPulling);

	bool IsBig() const { return bBig; }
	/** Alt i draget, og tallet som vises mens det teller opp dit. */
	int32 GetTotal() const { return Total; }
	int32 GetNumber() const { return FMath::RoundToInt32(Counted); }
	float GetShown() const;
	/** 1 idet det kommer mer, og raskt ned. */
	float GetPop() const { return bBig ? FMath::Exp(-9.f * Idle) : 0.f; }
	/** 1 for et lite drag, og stoerre jo mer det er. */
	float GetSize() const;

private:
	int32 Total = 0;
	double Counted = 0.0;
	float Age = 0.f;
	float Idle = 0.f;
	/** Det nivaaet hun var paa da draget begynte, trengte saa mye. */
	int32 Needed = 0;
	bool bBig = false;
	bool bWasPulling = false;
};
