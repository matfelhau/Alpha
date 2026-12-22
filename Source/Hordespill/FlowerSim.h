#pragma once

#include "CoreMinimal.h"

/** En blomst der en fiende doede. */
struct FFlower
{
	FVector2f Position = FVector2f(0.f, 0.f);
	float Age = 0.f;
	/** 0 = staar. Ellers sekunder siden den begynte aa visne. */
	float Wilt = 0.f;
	/** 0..1, farge og vinkel. */
	float Variation = 0.f;
	/** Eget nummer i runden, for plassen i listen endrer seg. */
	int32 Id = 0;
	bool IsWilting() const { return Wilt > 0.f; }
};

/** Alle blomstene, eldste foerst. Ren logikk, uten UObject. */
class FFlowerSim
{
public:
	static constexpr int32 MaxStanding = 200;
	static constexpr float GrowTime = 0.35f;
	static constexpr float WiltTime = 0.4f;
	/** Minste avstand i cm. Doer mange paa samme sted, brer blomstene seg utover i stedet for aa dekke hverandre. */
	static constexpr float Spacing = 50.f;
	/** Plass til de som visner mens nye kommer. Er det fullt, forsvinner den eldste med en gang. */
	static constexpr int32 MaxFlowers = MaxStanding + 100;

	void Reset();
	/** Er det for mange, begynner den eldste aa visne. */
	void Plant(const FVector2f& Position);
	void Step(float DeltaSeconds);
	/** Fjerner blomsten med en gang. false hvis den ikke finnes lenger. */
	bool Pick(int32 Id);

	int32 GetStandingCount() const { return Standing; }
	const TArray<FFlower>& GetFlowers() const { return Flowers; }
	/** 0..1, vokser fram og krymper bort. */
	static float GetSize(const FFlower& Flower);

private:
	bool IsFree(const FVector2f& Position) const;

	TArray<FFlower> Flowers;
	int32 Standing = 0;
	int32 Planted = 0;
};
