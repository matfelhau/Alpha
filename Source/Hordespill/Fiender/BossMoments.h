#pragma once

#include "CoreMinimal.h"
#include "EnemyKinds.h"

/** Tallene er forslag, bortsett fra at farten er lav i to sekunder. */
namespace MomentRules
{
	inline constexpr float ArriveTime = 2.f;
	/** Farten i spillet mens bossen vises. */
	inline constexpr float ArriveScale = 0.2f;
	/** Farten gaar mykt ned og opp igjen, innenfor ArriveTime. */
	inline constexpr float ArriveEase = 0.25f;
	/** Det siste treffet, i ekte sekunder. */
	inline constexpr float FinalTime = 1.3f;
	inline constexpr float FinalScale = 0.12f;
	inline constexpr float FinalEase = 0.3f;
	/** Saa lenge vises seieren, og saa lenge holder horden avstand. */
	inline constexpr float DefeatTime = 3.f;
	inline constexpr float EnemyCardTime = 5.f;
}

/** Oeyeblikkene naar en boss kommer og faller. Gaar i ekte sekunder, for farten i spillet endres underveis. Ren C++. */
class FBossMoments
{
public:
	void Reset() { *this = FBossMoments(); }
	void Arrive(EHordeKind Boss, float RunTime, bool bInPair = false);
	/** FinalDamage over 0 viser det siste treffet foerst, og seieren etterpaa. */
	void Defeat(EHordeKind Boss, float RunTime, float FinalDamage = 0.f);
	void Step(float RealSeconds);

	bool IsArriving() const { return ArriveAge >= 0.f; }
	bool IsFinalHit() const { return FinalAge >= 0.f; }
	/** Horden holder avstand. */
	bool IsCalm() const { return DefeatAge >= 0.f || FinalAge >= 0.f; }
	/** Farten spillet skal ha, 0..1. */
	float GetTimeScale() const;
	/** Hvor synlig skjermen er, 0..1. */
	float GetArrival() const { return GetShown(ArriveAge, MomentRules::ArriveTime); }
	float GetDefeat() const { return GetShown(DefeatAge, MomentRules::DefeatTime); }
	float GetFinal() const { return GetShown(FinalAge, MomentRules::FinalTime); }
	/** Hvor langt inn kameraet er, 0..1. Mykt inn og ut. */
	float GetCloseUp() const;
	/** Hvor mye maalerne skal vike, 0..1. */
	float GetTakeover() const { return FMath::Max(GetArrival(), GetFinal()); }
	bool IsTakingOver() const { return IsArriving() || IsFinalHit(); }
	float GetFinalDamage() const { return FinalDamage; }
	EHordeKind GetKind() const { return Kind; }
	/** Begge bossene kom samtidig. */
	bool IsPair() const { return bPair; }
	/** Kampen i sekunder av runden. */
	float GetFightTime() const { return FightTime; }

private:
	static float GetShown(float Age, float Length);

	EHordeKind Kind = EHordeKind::Count;
	bool bPair = false;
	/** -1 naar det ikke vises. */
	float ArriveAge = -1.f;
	float FinalAge = -1.f;
	float DefeatAge = -1.f;
	float FinalDamage = 0.f;
	float ArrivedAt = 0.f;
	float FightTime = 0.f;
};

/** Kortene for nye fiender, ett om gangen. Hver type vises en gang. Den vanlige fienden og bossene faar ikke kort. */
class FNewEnemyCards
{
public:
	/** Kalles for hver type som er ute. */
	void See(EHordeKind Kind);
	/** bCanShow er usant mens noe annet fyller skjermen. Da venter kortet. */
	void Step(float RealSeconds, bool bCanShow);
	/** Ny runde: det som vises forsvinner, men sette typer kommer ikke igjen. */
	void Clear();

	EHordeKind GetKind() const { return Queue.Num() > 0 ? Queue[0] : EHordeKind::Count; }
	float GetShown() const;

private:
	TArray<EHordeKind> Queue;
	uint32 Seen = 0;
	float Age = 0.f;
	bool bShowing = false;
};
