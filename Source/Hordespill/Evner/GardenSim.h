#pragma once

#include "CoreMinimal.h"
#include "../FlowerSim.h"
#include "../HordeSim.h"
#include "Templates/Function.h"

/** Alle tallene til Overgrowth, Q-evnen til Juniper. */
struct FOvergrowthSettings
{
	float Cooldown = 10.f;
	/** Nye blomster rundt henne, saa evnen virker ogsaa uten en hage fra foer. */
	int32 Flowers = 10;
	float PlantRadius = 260.f;
	/** Rankene brer seg saa langt ut fra hver blomst, og bruker GrowTime paa det. */
	float Radius = 130.f;
	float GrowTime = 0.5f;
	float Time = 3.5f;
	float Damage = 2.f;
	/** Sekunder mellom hver skade paa samme fiende. */
	float Interval = 0.5f;
	/** Fiender som staar fast, tar saa mye mer skade fra angrepene, hele runden. */
	float RootedDamage = 1.f;
};

/** Alle tallene til Harvest, E-evnen til Juniper. */
struct FHarvestSettings
{
	float Cooldown = 9.f;
	float Radius = 170.f;
	float Damage = 12.f;
	float Knockback = 500.f;
	/** En fiende tar skade fra hoeyst saa mange blomster, saa en tett hage ikke sletter en boss. */
	static constexpr int32 MaxHits = 3;
	/** Tiden fra en blomst til den neste er LinkTime ved LinkRange cm, og vokser med kvadratet. Tette klynger gaar som en lunte. */
	float LinkRange = 200.f;
	float LinkTime = 0.1f;
	/** Selv en blomst som staar helt alene, gaar av innen dette. */
	float MaxTime = 1.2f;
	/** Hver saa mange blomst vokser opp igjen der den sto. 0 = ingen. */
	int32 RegrowEvery = 0;
};

/** Hagen som vokser. Kjenner ikke horden, saa den kan testes alene. */
class FOvergrowthSim
{
public:
	explicit FOvergrowthSim(const FOvergrowthSettings& InSettings = FOvergrowthSettings()) : Settings(InSettings) {}

	void Reset() { Age = -1.f; }
	/** Ved rundestart. */
	void SetSettings(const FOvergrowthSettings& InSettings) { Settings = InSettings; }
	/** Planter rundt Center og setter hagen i gang. */
	void Begin(const FVector2f& Center, FFlowerSim& Garden);
	/** Strike faar hver staaende blomst og hvor langt rankene naar. Strike kan drepe fiender som blir til nye blomster. */
	void Step(float DeltaSeconds, const FFlowerSim& Garden, TFunctionRef<void(const FVector2f& Flower, float Radius)> Strike);

	bool IsGrowing() const { return Age >= 0.f; }
	/** 0..1: vokser fram, og visner den siste biten. */
	float GetSize() const;
	const FOvergrowthSettings& GetSettings() const { return Settings; }

private:
	/** Saa ofte sjekkes hele hagen. Rekkevidden rekker ikke aa endre seg mye imellom. */
	static constexpr float Pulse = 0.1f;

	FOvergrowthSettings Settings;
	/** Under null naar den ikke er i gang. */
	float Age = -1.f;
	float SincePulse = 0.f;
	TArray<FVector2f> Places;
};

/** Kjedereaksjonen. Rekkefoelgen bestemmes naar den starter, saa blomster fra fiendene den dreper, blir staaende. */
class FHarvestSim
{
public:
	explicit FHarvestSim(const FHarvestSettings& InSettings = FHarvestSettings()) : Settings(InSettings) {}

	void Reset() { Fuses.Reset(); Next = 0; }
	/** Ved rundestart. */
	void SetSettings(const FHarvestSettings& InSettings) { Settings = InSettings; }
	/** Starter fra den naermeste blomsten. false naar ingen staar. */
	bool Begin(const FVector2f& Player, const FFlowerSim& Garden);
	/** Kaller Burst for hver blomst som gaar av naa, og fjerner den fra hagen foerst. Struck er merkene den deler med hver tredje blomst. */
	void Step(float DeltaSeconds, FFlowerSim& Garden, TFunctionRef<void(const FVector2f& Flower, TBitArray<>& Struck)> Burst);

	bool IsRunning() const { return Next < Fuses.Num(); }
	/** Blomster som ikke har gaatt av ennaa. */
	int32 GetLeft() const { return Fuses.Num() - Next; }
	const FHarvestSettings& GetSettings() const { return Settings; }

private:
	struct FFuse
	{
		FVector2f Position = FVector2f(0.f, 0.f);
		int32 Id = 0;
		/** Sekunder etter starten. */
		float Time = 0.f;
	};

	float GetDelay(float DistanceSquared) const { return Settings.LinkTime * DistanceSquared / (Settings.LinkRange * Settings.LinkRange); }

	FHarvestSettings Settings;
	/** I rekkefoelgen de gaar av. */
	TArray<FFuse> Fuses;
	int32 Next = 0;
	float Age = 0.f;
	TBitArray<> Struck[FHarvestSettings::MaxHits];
};
