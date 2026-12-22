#pragma once

#include "CoreMinimal.h"

/** En knapp som maa holdes inne, saa et tilfeldig trykk ikke gjoer noe som ikke kan angres. */
struct FHoldSim
{
	static constexpr float Seconds = 0.9f;

	void Press() { bHeld = !bDone; }
	/** Slippes den for tidlig, renner den tom igjen. */
	void Release() { bHeld = false; }
	/** true en gang, i det den er full. */
	bool Tick(float DeltaSeconds)
	{
		const float Step = FMath::Max(0.f, DeltaSeconds) / Seconds;
		if (bDone) { return false; }
		Share = FMath::Clamp(Share + (bHeld ? Step : -2.f * Step), 0.f, 1.f);
		bDone = Share >= 1.f;
		return bDone;
	}
	/** 0 til 1. */
	float GetShare() const { return Share; }

private:
	float Share = 0.f;
	bool bHeld = false;
	bool bDone = false;
};
