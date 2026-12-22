#pragma once

#include "CoreMinimal.h"

/** Boelgen First Light gir Aurora. */
namespace WaveNumbers
{
	/** Andel av skaden i sveipet den kommer fra. */
	constexpr float DamageShare = 0.5f;
	/** Saa langt gaar den, regnet i rekkevidden til sveipet. */
	constexpr float Reach = 2.5f;
	constexpr float LifeTime = 0.3f;
	constexpr float Knockback = 200.f;
}

/** En boelge som gaar utover i buen til et sveip. Bare en om gangen: neste starter foerst tre sveip senere. */
class HORDESPILL_API FWaveSim
{
public:
	void Reset();
	/** StartRadius er rekkevidden til sveipet. Facing og Arc er i radianer. */
	void Launch(const FVector2f& InCenter, float InFacing, float InArc, float InStartRadius, float InDamage);
	/** Flytter fronten. false naar det ikke er noen boelge aa treffe med. */
	bool Step(float DeltaSeconds);
	/** Har fronten gaatt over fienden i det siste steget? */
	bool Reaches(const FVector2f& Offset, float EnemyRadius) const;

	bool IsActive() const { return bActive; }
	const FVector2f& GetCenter() const { return Center; }
	float GetRadius() const { return Radius; }
	float GetStartRadius() const { return StartRadius; }
	float GetFacing() const { return Facing; }
	float GetArc() const { return Arc; }
	float GetDamage() const { return Damage; }
	/** 1 ved start og 0 naar den er borte. */
	float GetFade() const { return FMath::Clamp(2.f * (1.f - Age / WaveNumbers::LifeTime), 0.f, 1.f); }
	/** Hver fiende treffes en gang per boelge. */
	TBitArray<>& GetStruck() { return Struck; }

private:
	TBitArray<> Struck;
	FVector2f Center = FVector2f(0.f, 0.f);
	float Facing = 0.f;
	float Arc = 0.f;
	float StartRadius = 0.f;
	float Radius = 0.f;
	float LastRadius = 0.f;
	float Damage = 0.f;
	float Age = 0.f;
	bool bActive = false;
};
