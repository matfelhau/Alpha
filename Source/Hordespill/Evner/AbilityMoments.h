#pragma once

#include "CoreMinimal.h"

/** Tidene for det som vises naar spilleren bruker en evne, i ekte sekunder. Tallene er forslag, bortsett fra at naerbildet varer i et halvt sekund. */
namespace AbilityMomentRules
{
	inline constexpr float NameIn = 0.1f;
	inline constexpr float NameOut = 0.3f;
	inline constexpr float NameTime = 1.1f;
	/** Den samme evnen maa hvile saa lenge foer navnet glimter igjen. Drop brukes paa hvert slag i musikken. */
	inline constexpr float NameRest = 4.f;

	inline constexpr float CloseUpTime = 0.5f;
	inline constexpr float CloseUpIn = 0.08f;
	inline constexpr float CloseUpOut = 0.1f;
	/** Farten i spillet mens naerbildet dekker horden. Unreal taaler ikke helt null. */
	inline constexpr float FrozenScale = 0.01f;
	/** Saa lenge tar farten paa aa komme tilbake, etter at alt er synlig igjen. */
	inline constexpr float Thaw = 0.2f;
}

/** Navnet paa evnen som ble brukt, og naerbildet av figuren naar det var den sterkeste. Ren C++. */
class FAbilityMoments
{
public:
	void Reset() { *this = FAbilityMoments(); }
	/** bStrongest er E. bCanFreeze er usant naar noe annet fyller skjermen, og da vises bare navnet. */
	void Use(FName InAbility, bool bStrongest, bool bCanFreeze);
	void Step(float RealSeconds);

	/** Den siste evnen som fikk navnet sitt vist, og hvor mange det har vaert. */
	FName GetAbility() const { return Ability; }
	int32 GetCount() const { return Count; }
	/** Hvor synlig navnet er, 0..1. Aldri samtidig med naerbildet, for der staar navnet ogsaa. */
	float GetNameShown() const { return GetShown(NameAge, AbilityMomentRules::NameTime, AbilityMomentRules::NameIn, AbilityMomentRules::NameOut); }
	/** Hvor synlig naerbildet er, 0..1. */
	float GetCloseUp() const { return GetShown(CloseUpAge, AbilityMomentRules::CloseUpTime, AbilityMomentRules::CloseUpIn, AbilityMomentRules::CloseUpOut); }
	bool IsCloseUp() const { return CloseUpAge >= 0.f && CloseUpAge < AbilityMomentRules::CloseUpTime; }
	/** Hvor langt naerbildet er kommet, 0..1. */
	float GetCloseUpPart() const { return FMath::Clamp(CloseUpAge / AbilityMomentRules::CloseUpTime, 0.f, 1.f); }
	/** Farten spillet skal ha, 0..1. */
	float GetTimeScale() const;

private:
	static float GetShown(float Age, float Length, float In, float Out);

	FName Ability;
	int32 Count = 0;
	/** -1 naar det ikke vises. */
	float NameAge = -1.f;
	float CloseUpAge = -1.f;
	float SinceUse = 0.f;
};
