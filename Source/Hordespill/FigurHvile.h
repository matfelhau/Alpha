#pragma once

#include "CoreMinimal.h"

/**
 * Det figuren gjoer naar hun staar stille: Idle i loekke, og paa Characters ett av hennes egne klipp mellom rundene.
 * Alle klipp starter og slutter i foerste bilde av Idle, saa bare et bytte midt i trenger overgang. Ren logikk, uten animasjoner.
 */
class FFigurHvile
{
public:
	static constexpr float BlendSeconds = 0.25f;
	static constexpr int32 Idle = INDEX_NONE;

	/** Idle eller plassen til klippet i listen. */
	int32 GetClip() const { return Clip; }
	double GetTime() const { return Time; }
	/** Det som tones ut. Vekten er 0 naar ingenting tones. */
	int32 GetOldClip() const { return OldClip; }
	double GetOldTime() const { return OldTime; }
	float GetOldWeight() const { return FMath::SmoothStep(0.f, 1.f, OldWeight); }

	/** bLively spiller klippene, og begynner med ett med en gang. Lengdene er i sekunder. */
	void Step(float DeltaSeconds, bool bLively, double IdleLength, TConstArrayView<double> ClipLengths)
	{
		const bool bStarted = bLively && !bWasLively;
		bWasLively = bLively;
		Time += DeltaSeconds;
		OldTime += DeltaSeconds;
		OldWeight = FMath::Max(0.f, OldWeight - DeltaSeconds / BlendSeconds);
		if (bStarted && ClipLengths.Num() > 0) { Blend(TakeNext(ClipLengths.Num())); }
		else if (Clip != Idle && (!bLively || !ClipLengths.IsValidIndex(Clip))) { Blend(Idle); }

		const double Length = Clip == Idle ? IdleLength : ClipLengths[Clip];
		if (Length <= 0.0) { Time = 0.0; return; }
		if (Time < Length) { return; }
		Time = FMath::Fmod(Time, Length);
		if (Clip != Idle) { Clip = Idle; }
		else if (bLively && ClipLengths.Num() > 0) { Clip = TakeNext(ClipLengths.Num()); }
	}

private:
	int32 TakeNext(int32 Count)
	{
		const int32 Taken = Next % Count;
		Next = (Taken + 1) % Count;
		return Taken;
	}

	void Blend(int32 NewClip)
	{
		OldClip = Clip;
		OldTime = Time;
		OldWeight = 1.f;
		Clip = NewClip;
		Time = 0.0;
	}

	int32 Clip = Idle;
	int32 OldClip = Idle;
	int32 Next = 0;
	double Time = 0.0;
	double OldTime = 0.0;
	float OldWeight = 0.f;
	bool bWasLively = false;
};
