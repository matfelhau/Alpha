#pragma once

#include "CoreMinimal.h"
#include "HordeSim.h"
#include "Templates/Function.h"

/** Alle tallene til Lyric staar her. */
struct FChordSettings
{
	float Damage = 6.f;
	float Knockback = 170.f;
	float StartRadius = 40.f;
	float MaxRadius = 430.f;
	/** Hvor fort lydringen brer seg, cm/s. */
	float Speed = 1150.f;
	/** Ringen toner ut etter at den er fremme. */
	float FadeTime = 0.16f;
};

/** En lydring. Den staar der den ble slaatt, og treffer hver fiende hoeyst en gang. */
struct FChordRing
{
	FVector2f Center = FVector2f(0.f, 0.f);
	float Age = 0.f;
	int64 Beat = 0;
	TBitArray<> Struck;
};

/** Ren simulering av lydringene. */
class FChordSim
{
public:
	/** Skal treffe alle innenfor Radius som ikke er merket i Ring.Struck, og merke dem. */
	using FStrike = TFunctionRef<void(FChordRing& Ring, float Radius)>;

	explicit FChordSim(const FChordSettings& InSettings = FChordSettings()) : Settings(InSettings) {}

	void Reset() { Rings.Reset(); }
	/** Age er tiden siden slaget, saa ringen er like stor uansett bildefrekvens. */
	void Play(const FVector2f& Center, int64 Beat, float Age);
	/** Flytter ringene som fantes fra foer, og lar alle slaa. */
	void Step(float DeltaSeconds, FStrike Strike);

	float GetRadius(const FChordRing& Ring) const { return FMath::Min(Settings.MaxRadius, Settings.StartRadius + Settings.Speed * Ring.Age); }
	float GetReachTime() const { return (Settings.MaxRadius - Settings.StartRadius) / Settings.Speed; }
	/** 1 mens ringen brer seg, saa ned mot 0. */
	float GetFade(const FChordRing& Ring) const { return 1.f - FMath::Clamp((Ring.Age - GetReachTime()) / Settings.FadeTime, 0.f, 1.f); }
	const TArray<FChordRing>& GetRings() const { return Rings; }
	const FChordSettings& GetSettings() const { return Settings; }

private:
	FChordSettings Settings;
	TArray<FChordRing> Rings;
};
