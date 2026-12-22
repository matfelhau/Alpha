#include "BossMoments.h"

void FBossMoments::Arrive(EHordeKind Boss, float RunTime)
{
	Reset();
	Kind = Boss;
	ArriveAge = 0.f;
	ArrivedAt = RunTime;
}

void FBossMoments::Defeat(EHordeKind Boss, float RunTime)
{
	Kind = Boss;
	ArriveAge = -1.f;
	DefeatAge = 0.f;
	FightTime = FMath::Max(0.f, RunTime - ArrivedAt);
}

void FBossMoments::Step(float RealSeconds)
{
	if (ArriveAge >= 0.f && (ArriveAge += RealSeconds) >= MomentRules::ArriveTime) { ArriveAge = -1.f; }
	if (DefeatAge >= 0.f && (DefeatAge += RealSeconds) >= MomentRules::DefeatTime) { DefeatAge = -1.f; }
}

float FBossMoments::GetTimeScale() const
{
	if (ArriveAge < 0.f) { return 1.f; }
	const float Slow = FMath::Clamp(FMath::Min(ArriveAge, MomentRules::ArriveTime - ArriveAge) / MomentRules::ArriveEase, 0.f, 1.f);
	return FMath::Lerp(1.f, MomentRules::ArriveScale, Slow);
}

float FBossMoments::GetShown(float Age, float Length)
{
	return Age < 0.f ? 0.f : FMath::Clamp(FMath::Min(Age / 0.18f, (Length - Age) / 0.3f), 0.f, 1.f);
}

void FNewEnemyCards::See(EHordeKind Kind)
{
	const uint32 Bit = 1u << static_cast<uint32>(Kind);
	if (Kind == EHordeKind::Gloamling || Kind >= EHordeKind::Count || EnemyKinds::IsBoss(Kind) || (Seen & Bit) != 0) { return; }
	Seen |= Bit;
	Queue.Add(Kind);
}

void FNewEnemyCards::Step(float RealSeconds, bool bCanShow)
{
	bShowing = bCanShow && Queue.Num() > 0;
	if (!bShowing) { return; }
	Age += RealSeconds;
	if (Age < MomentRules::EnemyCardTime) { return; }
	Queue.RemoveAt(0);
	Age = 0.f;
	bShowing = Queue.Num() > 0;
}

void FNewEnemyCards::Clear()
{
	Queue.Reset();
	Age = 0.f;
	bShowing = false;
}

float FNewEnemyCards::GetShown() const
{
	return bShowing ? FMath::Clamp(FMath::Min(Age / 0.25f, (MomentRules::EnemyCardTime - Age) / 0.4f), 0.f, 1.f) : 0.f;
}
