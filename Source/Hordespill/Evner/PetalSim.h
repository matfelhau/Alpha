#pragma once

#include "CoreMinimal.h"
#include "../FlowerSim.h"
#include "Templates/Function.h"

/** Alle tallene til Petal Ring, grunnangrepet til Maya. */
struct FPetalRingSettings
{
	float Interval = 1.f;
	int32 Petals = 8;
	float StartRadius = 60.f;
	float EndRadius = 400.f;
	/** Sekunder ut til EndRadius, og radianer de snurrer paa veien. */
	float Time = 0.9f;
	float Turn = 2.6f;
	float PetalRadius = 46.f;
	float Damage = 9.f;
	float Knockback = 140.f;
};

/** Alle tallene til Safe Garden, Q-evnen til Maya. */
struct FSafeGardenSettings
{
	float Cooldown = 14.f;
	float Radius = 330.f;
	float Time = 6.f;
	float GrowTime = 0.4f;
	/** Liv per sekund mens hun staar inne. Hun har 100. */
	float Heal = 4.f;
	/** Hele bredden paa kanten som holder fiendene fast. */
	float Edge = 90.f;
	float Damage = 2.f;
	float Interval = 0.5f;
	/** Plantes langs kanten. */
	int32 Flowers = 14;
};

/** Alle tallene til Golden Hour, E-evnen til Maya. */
struct FGoldenHourSettings
{
	float Cooldown = 12.f;
	float Time = 3.5f;
	float Speed = 620.f;
	/** Styrken vokser med antall blomster, opp til den fulle ved FullCount. */
	float Radius = 170.f;
	float MaxRadius = 400.f;
	float Damage = 3.f;
	float MaxDamage = 8.f;
	int32 FullCount = 120;
	/** Sekunder mellom hver gang en fiende i stormen tar skade. */
	float Interval = 0.25f;
};

/** Kronbladene som sirkler ut. De foelger henne, og hver boelge treffer hver fiende en gang. */
class HORDESPILL_API FPetalRingSim
{
public:
	struct FWave
	{
		float Age = 0.f;
		/** Ganges med alle maal. */
		float Area = 1.f;
		/** Ganges med skaden, over 1 naar boelgen er kritisk. */
		float Power = 1.f;
		float Angle = 0.f;
		TBitArray<> Struck;
	};
	/** Alle i Reach kan vaere truffet. Spoer Hits om hver enkelt. */
	using FStrike = TFunctionRef<void(FWave& Wave, float Reach)>;

	explicit FPetalRingSim(const FPetalRingSettings& InSettings = FPetalRingSettings()) : Settings(InSettings) {}

	void Reset() { Waves.Reset(); Cooldown = 0.f; Count = 0; }
	/** true naar en ny boelge skal ut. Kall Launch da. */
	bool TickTrigger(float DeltaSeconds, bool bHasTarget, float AttackSpeed);
	void Launch(float Area, float Power = 1.f);
	void Step(float DeltaSeconds, FStrike Strike);

	bool Hits(const FWave& Wave, const FVector2f& Offset, float EnemyRadius) const;
	float GetRadius(const FWave& Wave) const;
	/** Fra henne til kronbladet. */
	FVector2f GetPetal(const FWave& Wave, int32 Petal) const;
	const TArray<FWave>& GetWaves() const { return Waves; }
	const FPetalRingSettings& GetSettings() const { return Settings; }

private:
	/** Lengre bilder deles opp, saa bladene aldri hopper over en fiende. */
	static constexpr float MaxStep = 1.f / 60.f;
	static constexpr int32 MaxWaves = 6;

	FPetalRingSettings Settings;
	TArray<FWave> Waves;
	float Cooldown = 0.f;
	int32 Count = 0;
};

/** Hagen som leger henne. Staar der hun plantet den. */
class HORDESPILL_API FSafeGardenSim
{
public:
	explicit FSafeGardenSim(const FSafeGardenSettings& InSettings = FSafeGardenSettings()) : Settings(InSettings) {}

	void Reset() { Age = -1.f; }
	void Begin(const FVector2f& InCenter, float Area, FFlowerSim& Garden);
	/** Livet hun faar i dette bildet. Strike kalles i fast takt, og skal ramme dem som er paa kanten. */
	float Step(float DeltaSeconds, const FVector2f& Player, TFunctionRef<void()> Strike);

	bool IsActive() const { return Age >= 0.f; }
	bool IsAtEdge(const FVector2f& Offset, float EnemyRadius) const;
	/** 0..1: vokser fram, og visner den siste biten. */
	float GetSize() const;
	const FVector2f& GetCenter() const { return Center; }
	float GetRadius() const { return Radius; }
	const FSafeGardenSettings& GetSettings() const { return Settings; }

private:
	FSafeGardenSettings Settings;
	FVector2f Center = FVector2f(0.f, 0.f);
	float Radius = 0.f;
	/** Under null naar den ikke finnes. */
	float Age = -1.f;
	float SinceStrike = 0.f;
};

/** Den gylne stormen. Tar alle blomstene og feier mot fiendene. */
class HORDESPILL_API FGoldenHourSim
{
public:
	explicit FGoldenHourSim(const FGoldenHourSettings& InSettings = FGoldenHourSettings()) : Settings(InSettings) {}

	void Reset() { Age = -1.f; Joined.Reset(); }
	/** Plukker hele hagen. false naar ingen blomster staar. */
	bool Begin(const FVector2f& Player, FFlowerSim& Garden);
	/** Target er den naermeste fienden, eller null. Strike kalles i fast takt. */
	void Step(float DeltaSeconds, const FVector2f* Target, TFunctionRef<void()> Strike);

	bool IsActive() const { return Age >= 0.f; }
	const FVector2f& GetCenter() const { return Center; }
	float GetRadius() const { return FMath::Lerp(Settings.Radius, Settings.MaxRadius, Share); }
	float GetDamage() const { return FMath::Lerp(Settings.Damage, Settings.MaxDamage, Share); }
	float GetAge() const { return Age; }
	/** 0..1: samler seg, og loeser seg opp. */
	float GetSize() const;
	/** Der blomstene sto. Bare til tegning. */
	const TArray<FVector2f>& GetJoined() const { return Joined; }
	const FGoldenHourSettings& GetSettings() const { return Settings; }

private:
	FGoldenHourSettings Settings;
	TArray<FVector2f> Joined;
	FVector2f Center = FVector2f(0.f, 0.f);
	FVector2f Velocity = FVector2f(0.f, 0.f);
	/** Hvor mange blomster som ble med, 0..1. */
	float Share = 0.f;
	float Age = -1.f;
	float SinceStrike = 0.f;
};
