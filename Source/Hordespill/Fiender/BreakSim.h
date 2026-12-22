#pragma once

#include "CoreMinimal.h"

/** Tallene til linjen som velter bossen. De er forslag. Livet til bossene er oekt like mye som brudd hjelper, saa kampen ikke blir lettere. */
namespace BreakRules
{
	/** Fra spilleren til kanten av bossen, i cm. Bare skade herfra fyller linjen. */
	inline constexpr float CloseRange = 260.f;
	/** Lenger unna enn dette toemmes den. */
	inline constexpr float FarRange = 420.f;
	/** Andelen av hele livet som maa slaas bort for foerste brudd, og hvor mye mer hvert nytt brudd krever. */
	inline constexpr float Need = 0.2f;
	inline constexpr float NeedGrowth = 1.3f;
	/** Andel av linjen i sekundet. */
	inline constexpr float Drain = 0.14f;
	inline constexpr float BrokenTime = 3.f;
	inline constexpr float HurtScale = 1.8f;
	/** Herfra sier skjermen fra. */
	inline constexpr float Almost = 0.8f;
	inline constexpr float BossHealth = 1.2f;
}

/** Linjen under livet til bossen. Fylles naar spilleren slaar haardt tett paa. Ren C++. */
class FBossBreak
{
public:
	void Reset() { *this = FBossBreak(); }
	/** Lost er andelen av hele livet bossen mistet siden sist. Edge er avstanden fra spilleren til kanten av den. true i det den velter. */
	bool Step(float DeltaSeconds, float Lost, float Edge);

	bool IsBroken() const { return BrokenLeft > 0.f; }
	bool IsAlmost() const { return !IsBroken() && Fill >= BreakRules::Almost; }
	/** Det linjen viser, 0..1. Mens bossen ligger, er det tiden som er igjen. */
	float GetShown() const { return IsBroken() ? BrokenLeft / BreakRules::BrokenTime : Fill; }
	/** Hvor mange ganger den er veltet. */
	int32 GetCount() const { return Count; }

private:
	float Fill = 0.f;
	float BrokenLeft = 0.f;
	int32 Count = 0;
};
