#pragma once

#include "CoreMinimal.h"
#include "BeatClock.h"
#include "HordeSim.h"
#include "Upgrades/UpgradeSim.h"
#include "Templates/Function.h"

/** Alle tallene til Lyric staar her. */
struct FChordSettings
{
	float Damage = 4.f;
	float Knockback = 170.f;
	float StartRadius = 40.f;
	float MaxRadius = 430.f;
	/** Hvor fort lydringen brer seg, cm/s. */
	float Speed = 1150.f;
	/** Ringen toner ut etter at den er fremme. */
	float FadeTime = 0.16f;
	/** Encore spiller saa mange av de siste ringene om igjen. */
	int32 EncoreRings = 5;
	float EncoreCooldown = 10.f;
	/** Faktor paa skaden i Encore. */
	float EncorePower = 1.f;
	/** Saa mange ganger kan Encore brukes paa rad. */
	int32 EncoreUses = 1;
	/** Hvert slag med dette nummeret gir en ring til like etter. 0 = aldri. */
	int32 DoubleEvery = 0;
	float DoubleDelay = 0.12f;
};

/** En lydring. Den staar der den ble slaatt, og treffer hver fiende hoeyst en gang. */
struct FChordRing
{
	FVector2f Center = FVector2f(0.f, 0.f);
	float Age = 0.f;
	int64 Beat = 0;
	/** Faktor paa stoerrelsen, satt da ringen ble slaatt. */
	float Area = 1.f;
	/** Faktor paa skaden, fra kjeden til Drop og fra kritiske slag. */
	float Power = 1.f;
	/** Stopper fiendene saa lenge, naar kjeden til Drop er full. */
	float Stop = 0.f;
	/** Burst for Encore, og hjelperens egen naar Lyric er med i laget. */
	EHordeDamage Source = EHordeDamage::Basic;
	TBitArray<> Struck;
};

/** Angrepene foelger takten. Raskere angrep gir ekstra ringer midt mellom to slag, saa musikken fortsatt passer. */
class FChordRhythm
{
public:
	void Reset() { Charge = 0.f; bOffbeat = false; }

	/** Kaller Play(BeatsBack, Age) for hvert slag og mellomslag som falt i dette bildet, i rekkefoelge. */
	template <typename PlayType>
	void Advance(const FBeatClock& Clock, float AttackSpeed, PlayType&& Play)
	{
		const float Half = Clock.GetBeatLength() * 0.5f;
		for (int32 Back = Clock.GetPassed() - 1; Back >= 0; --Back)
		{
			if (bOffbeat) { Play(Back + 1, Clock.GetAge(Back) + Half); }
			Play(Back, Clock.GetAge(Back));
			// Hoeyst ett mellomslag per slag. Resten blir med til neste slag.
			Charge += FMath::Max(0.f, AttackSpeed - 1.f);
			bOffbeat = Charge >= 1.f - UE_KINDA_SMALL_NUMBER;
			if (bOffbeat) { Charge = FMath::Clamp(Charge - 1.f, 0.f, 1.f); }
		}
		if (bOffbeat && Clock.GetAge() >= Half)
		{
			bOffbeat = false;
			Play(0, Clock.GetAge() - Half);
		}
	}

private:
	float Charge = 0.f;
	bool bOffbeat = false;
};

/** Ren simulering av lydringene. */
class FChordSim
{
public:
	/** Skal treffe alle innenfor Radius som ikke er merket i Ring.Struck, og merke dem. */
	using FStrike = TFunctionRef<void(FChordRing& Ring, float Radius)>;

	explicit FChordSim(const FChordSettings& InSettings = FChordSettings()) : Settings(InSettings) {}

	void Reset() { Rings.Reset(); Latest.Reset(); }
	/** Ved rundestart. */
	void SetSettings(const FChordSettings& InSettings) { Settings = InSettings; }
	/** Age er tiden siden slaget, saa ringen er like stor uansett bildefrekvens. */
	void Play(const FVector2f& Center, int64 Beat, float Age, float Area = 1.f, float Power = 1.f, float Stop = 0.f);
	/** Etter Play og PlayEchoes: ringen til paa hvert fjerde slag, med samme Age som i Play. */
	void PlayDouble(float Age);
	/** Spiller de siste ringene om igjen samtidig, der de ble slaatt og like sterke. Gir antallet. */
	int32 Encore();
	/** Count ringer paa samme sted samtidig, for Lyric som hjelper. De huskes ikke av Encore. */
	void PlayTogether(const FVector2f& Center, int32 Count, float Area, EHordeDamage Source, float Power = 1.f);
	bool CanEncore() const { return Latest.Num() > 0; }
	/** Ekko av den siste ringen, fra samme sted. Delay er sekunder mellom dem. Alderen er under 0 til ekkoet starter. */
	void PlayEchoes(int32 Count, float Delay, float Strength);
	static bool HasStarted(const FChordRing& Ring) { return Ring.Age >= 0.f; }
	/** Flytter ringene som fantes fra foer, og lar alle slaa. */
	void Step(float DeltaSeconds, FStrike Strike);

	float GetRadius(const FChordRing& Ring) const { return Ring.Area * FMath::Min(Settings.MaxRadius, Settings.StartRadius + Settings.Speed * Ring.Age); }
	float GetReachTime() const { return (Settings.MaxRadius - Settings.StartRadius) / Settings.Speed; }
	/** 1 mens ringen brer seg, saa ned mot 0. */
	float GetFade(const FChordRing& Ring) const { return 1.f - FMath::Clamp((Ring.Age - GetReachTime()) / Settings.FadeTime, 0.f, 1.f); }
	const TArray<FChordRing>& GetRings() const { return Rings; }
	const FChordSettings& GetSettings() const { return Settings; }
	float GetDamage(const FUpgradeFactors& Factors, float Power = 1.f) const { return Settings.Damage * Factors.Damage * Power; }

private:
	struct FPlayed
	{
		FVector2f Center = FVector2f(0.f, 0.f);
		int64 Beat = 0;
		float Area = 1.f;
		float Power = 1.f;
		float Stop = 0.f;
	};

	FChordRing& AddRing(const FPlayed& From, float Age);

	FChordSettings Settings;
	TArray<FChordRing> Rings;
	/** De siste vanlige ringene, eldste foerst. */
	TArray<FPlayed> Latest;
};
