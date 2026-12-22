#pragma once

#include "CoreMinimal.h"

class FHordeSim;

/** Reaksjonen mellom Burning og Soaked: vannet koker, og en dampsky skader fiendene rundt. */
namespace SteamRules
{
	inline constexpr float Radius = 170.f;
	inline constexpr float Life = 2.5f;
	/** Skyen vokser fram paa denne tiden, og toner ut paa den siste. Skaden gjelder hele skyen hele tiden. */
	inline constexpr float GrowTime = 0.2f;
	inline constexpr float FadeTime = 0.6f;
	/** Reagerer en fiende saa naer midten av en sky, varer den skyen lenger i stedet for at det blir en ny. */
	inline constexpr float JoinRadius = 110.f;
	/** Hver fiende tar skade hoeyst en gang per slag, uansett hvor mange skyer den staar i. */
	inline constexpr float HurtInterval = 0.5f;
	inline constexpr float Damage = 3.f;
}

struct FSteamCloud
{
	FVector2f Position = FVector2f(0.f, 0.f);
	/** Siden den kom, til tegningen. */
	float Age = 0.f;
	float Left = SteamRules::Life;
	/** 0..1, hvor stor den er tegnet. */
	float GetShown() const { return FMath::Min(1.f, Age / SteamRules::GrowTime) * FMath::Clamp(Left / SteamRules::FadeTime, 0.f, 1.f); }
};

class FSteamSim
{
public:
	/** Er det fullt, viker den som snart er borte. */
	static constexpr int32 MaxClouds = 24;

	FSteamSim();
	void Reset();
	void Add(const FVector2f& Position);
	/** bActive er false naar runden er over, og da skader den ikke. */
	void Step(float DeltaSeconds, FHordeSim& Horde, bool bActive);
	/** Ganges med stoerrelsen paa alle skyene. */
	void SetReach(float InReach) { Reach = InReach; }
	float GetRadius() const { return SteamRules::Radius * Reach; }
	const TArray<FSteamCloud>& GetClouds() const { return Clouds; }

private:
	TArray<FSteamCloud> Clouds;
	/** Fiendene som er tatt i dette slaget, etter tegneplass. */
	TBitArray<> Struck;
	float UntilHurt = 0.f;
	float Reach = 1.f;
};
