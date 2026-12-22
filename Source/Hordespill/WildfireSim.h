#pragma once

#include "CoreMinimal.h"

class FFlowerSim;
class FHordeSim;

/** Reaksjonen mellom Burning og Rooted: blomstene i naerheten tar fyr, brannen sprer seg i hagen, og fiender i den brenner. */
namespace WildfireRules
{
	/** Saa langt fra fienden som reagerte, blomstene tar fyr. */
	inline constexpr float IgniteRadius = 200.f;
	/** Blomsten er borte etter dette. */
	inline constexpr float BurnTime = 2.5f;
	/** Til en brennende blomst tenner naboene, og hvor langt unna de kan staa. */
	inline constexpr float SpreadTime = 0.45f;
	inline constexpr float SpreadRadius = 150.f;
	/** Rundt hver blomst. Hver fiende tar skade hoeyst en gang per slag, uansett hvor mange blomster den staar i. */
	inline constexpr float HurtRadius = 85.f;
	inline constexpr float HurtInterval = 0.5f;
	inline constexpr float Damage = 3.f;
}

struct FBurningFlower
{
	/** Se FFlower::Id. */
	int32 Id = 0;
	FVector2f Position = FVector2f(0.f, 0.f);
	float Age = 0.f;
	bool bSpread = false;
};

/** Blomstene som brenner. Kjenner blomstene paa nummeret, for plassen deres i FFlowerSim endrer seg. */
class FWildfireSim
{
public:
	/** Flere enn dette brenner ikke samtidig, saa brannen ikke dekker horden. */
	static constexpr int32 MaxBurning = 60;

	FWildfireSim();
	void Reset();
	/** Tenner blomstene innenfor Radius. Gir antallet som tok fyr. */
	int32 Ignite(const FVector2f& Center, float Radius, const FFlowerSim& Flowers);
	/** Sprer brannen, skader horden og fjerner det som er brent opp. bActive er false naar runden er over, og da skader den ikke. */
	void Step(float DeltaSeconds, FFlowerSim& Flowers, FHordeSim& Horde, bool bActive);
	const TArray<FBurningFlower>& GetBurning() const { return Burning; }

private:
	bool IsBurning(int32 Id) const;

	TArray<FBurningFlower> Burning;
	/** Fiendene som er tatt i dette slaget, etter tegneplass. */
	TBitArray<> Struck;
	float UntilHurt = 0.f;
};
