#include "AbilityMoments.h"

using namespace AbilityMomentRules;

void FAbilityMoments::Use(FName InAbility, bool bStrongest, bool bCanFreeze)
{
	const bool bRepeated = Count > 0 && InAbility == Ability && SinceUse < NameRest;
	SinceUse = 0.f;
	const bool bCloseUp = bStrongest && bCanFreeze;
	if (bRepeated && !bCloseUp) { return; }
	Ability = InAbility;
	++Count;
	NameAge = bCloseUp ? -1.f : 0.f;
	// Et nytt navn midt i naerbildet skal ikke bytte teksten i det.
	CloseUpAge = bCloseUp ? 0.f : -1.f;
}

void FAbilityMoments::Step(float RealSeconds)
{
	SinceUse += RealSeconds;
	if (NameAge >= 0.f && (NameAge += RealSeconds) >= NameTime) { NameAge = -1.f; }
	if (CloseUpAge >= 0.f && (CloseUpAge += RealSeconds) >= CloseUpTime + Thaw) { CloseUpAge = -1.f; }
}

float FAbilityMoments::GetTimeScale() const
{
	if (CloseUpAge < 0.f) { return 1.f; }
	return FMath::Lerp(FrozenScale, 1.f, FMath::Clamp((CloseUpAge - CloseUpTime) / Thaw, 0.f, 1.f));
}

float FAbilityMoments::GetShown(float Age, float Length, float In, float Out)
{
	if (Age < 0.f || Age >= Length) { return 0.f; }
	return FMath::Clamp(FMath::Min(Age / In, (Length - Age) / Out), 0.f, 1.f);
}
