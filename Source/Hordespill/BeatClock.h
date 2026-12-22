#pragma once

#include "CoreMinimal.h"

/**
 * Den felles takten i spillet. Lyrics angrep foelger den, og musikken skal gjoere det samme.
 * Foelger spilltiden: staar stille i pause, og mister ingen slag naar et bilde tar lang tid.
 */
class FBeatClock
{
public:
	explicit FBeatClock(float BeatsPerMinute = 110.f) : BeatLength(60.0 / FMath::Max(1.f, BeatsPerMinute)) {}

	void Reset() { Beat = 0; IntoBeat = 0.0; Passed = 0; }

	void Advance(float DeltaSeconds)
	{
		Passed = 0;
		// Fanger ogsaa NaN.
		if (!(DeltaSeconds > 0.f)) { return; }
		IntoBeat += DeltaSeconds;
		while (IntoBeat >= BeatLength)
		{
			IntoBeat -= BeatLength;
			++Beat;
			++Passed;
		}
	}

	/** Slag som falt i dette bildet. */
	int32 GetPassed() const { return Passed; }
	/** Hvor lenge siden slaget falt. 0 er det siste, 1 det foer. */
	float GetAge(int32 BeatsBack = 0) const { return static_cast<float>(IntoBeat + BeatsBack * BeatLength); }
	float GetTimeToNext() const { return static_cast<float>(BeatLength - IntoBeat); }
	float GetBeatLength() const { return static_cast<float>(BeatLength); }
	int64 GetBeat() const { return Beat; }

private:
	double BeatLength;
	double IntoBeat = 0.0;
	int64 Beat = 0;
	int32 Passed = 0;
};
