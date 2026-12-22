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

	/**
	 * bLively spiller klippene, og begynner med ett med en gang. Lengdene er i sekunder.
	 * Med Pose spilles bare det klippet mellom rundene av Idle, og et ukjent klipp gir bare Idle. Uten gaar alle paa omgang.
	 */
	void Step(float DeltaSeconds, bool bLively, double IdleLength, TConstArrayView<double> ClipLengths, TOptional<int32> Pose = {})
	{
		// En ny positur skal synes med en gang.
		const bool bStarted = bLively && (!bWasLively || Pose != LastPose);
		bWasLively = bLively;
		LastPose = Pose;
		const bool bHasActs = Pose.IsSet() ? ClipLengths.IsValidIndex(Pose.GetValue()) : ClipLengths.Num() > 0;
		auto Pick = [&]() { return Pose.IsSet() ? Pose.GetValue() : TakeNext(ClipLengths.Num()); };
		Time += DeltaSeconds;
		OldTime += DeltaSeconds;
		OldWeight = FMath::Max(0.f, OldWeight - DeltaSeconds / BlendSeconds);
		if (bStarted && bHasActs) { Blend(Pick()); }
		else if (Clip != Idle && (!bLively || !bHasActs || !ClipLengths.IsValidIndex(Clip))) { Blend(Idle); }

		const double Length = Clip == Idle ? IdleLength : ClipLengths[Clip];
		if (Length <= 0.0) { Time = 0.0; return; }
		if (Time < Length) { return; }
		Time = FMath::Fmod(Time, Length);
		if (Clip != Idle) { Clip = Idle; }
		else if (bLively && bHasActs) { Clip = Pick(); }
	}

private:
	int32 TakeNext(int32 Count)
	{
		// Kalles bare med klipp, men kompilatoren kan ikke vite det.
		if (Count <= 0) { return Idle; }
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
	TOptional<int32> LastPose;
};
