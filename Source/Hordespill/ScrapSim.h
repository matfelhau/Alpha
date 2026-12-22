#pragma once

#include "HordespillTypes.h"
#include "Math/RandomStream.h"

class FHordeSim;

/**
 * Magnetized (Magnetism): doede etterlater skrap, og levende magnetiserte trekker det til seg og tar skade av det.
 * Tallene ligger her. FHordeSim holder tiden for hver fiende.
 */
namespace MagnetRules
{
	inline constexpr float Time = 5.f;
	/** Skrap fra hver magnetiserte fiende som doer. */
	inline constexpr int32 Pieces = 2;
	inline constexpr float ScrapDamage = 6.f;
	inline constexpr float ScrapKnockback = 120.f;
	/** Saa langt unna trekker en magnetisert fiende. */
	inline constexpr float ScrapRange = 650.f;
	/** Skrap ingen trekker paa, forsvinner etter dette. */
	inline constexpr float ScrapLife = 6.f;

	/** Prosjektilene til spilleren svinger mot magnetiserte innenfor dette. */
	inline constexpr float ShotRange = 420.f;
	/** Radianer per sekund. */
	inline constexpr float ShotTurn = 5.f;
}

struct FScrap
{
	FVector2f Position = FVector2f(0.f, 0.f);
	FVector2f Velocity = FVector2f(0.f, 0.f);
	float Age = 0.f;
	/** 0 mens den ligger. */
	float Speed = 0.f;
	/** Fast tilfeldig tall, til tegningen. */
	float Variation = 0.f;
};

/** Alt skrapet paa bakken og i lufta. Fast tak, saa mange drap paa en gang ikke koster mer. */
class FScrapSim
{
public:
	static constexpr int32 MaxPieces = 160;
	/** Spretter ut fra den doede foerst, saa man ser det foer det flyr. */
	static constexpr float HopTime = 0.35f;

	FScrapSim();
	void Reset();
	void Drop(const FVector2f& Position);
	/** Flytter skrapet og skader dem det treffer. bActive er false naar runden er over, og da ligger alt stille. Gir antall treff. */
	int32 Step(float DeltaSeconds, FHordeSim& Horde, bool bActive);
	const TArray<FScrap>& GetPieces() const { return Items; }

private:
	TArray<FScrap> Items;
	FRandomStream Random;
};
