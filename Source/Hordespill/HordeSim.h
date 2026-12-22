#pragma once

#include "CoreMinimal.h"
#include "ElementEffects.h"
#include "HordespillTypes.h"
#include "Math/RandomStream.h"
#include "Templates/Function.h"

/** Kald tilstand per fiende. Posisjon, fart, dytt og radius ligger i egne arrayer. */
struct FHordeEnemyState
{
	FVector2f Facing = FVector2f(1.f, 0.f);
	float Health = 0.f;
	float Flash = 0.f;
	float Stun = 0.f;
	float SpeedScale = 1.f;
	float Phase = 0.f;
	float Age = 0.f;
	float Variation = 0.f;
	/** Fast tegneplass saa lenge fienden lever (og doer), saa instanser ikke bytter plass. */
	int32 Slot = INDEX_NONE;
};

/** Doedsanimasjon. Teller ikke som levende og kan ikke treffes. */
struct FHordeDying
{
	FVector2f Position = FVector2f(0.f, 0.f);
	FVector2f Velocity = FVector2f(0.f, 0.f);
	FVector2f Facing = FVector2f(1.f, 0.f);
	float Radius = 0.f;
	float Phase = 0.f;
	float Age = 0.f;
	int32 Slot = INDEX_NONE;
};

/** Et drap, uansett hva som drepte fienden. */
struct FHordeDeath
{
	FVector2f Position = FVector2f(0.f, 0.f);
	/** Drept av Bloom, eller mens den ble holdt fast. */
	bool bFlower = false;
};

struct FHordeSimHit
{
	bool bHit = false;
	bool bKilled = false;
	/** Hvor langs segmentet kula traff, 0..1. */
	float Time = 0.f;
	FVector2f EnemyPosition = FVector2f(0.f, 0.f);
};

/** Hele hordelogikken i ren C++, uten UObject og UWorld. XY i cm. */
class FHordeSim
{
public:
	static constexpr int32 MaxDying = 256;
	static constexpr int32 MaxSlots = Hordespill::MaxEnemies + MaxDying;
	static constexpr float DeathDuration = 0.3f;
	static constexpr float SpawnMinDistance = 1500.f;
	static constexpr float SpawnMaxDistance = 1900.f;

	explicit FHordeSim(int32 Seed = 1);

	/** Fjerner alt og nullstiller tellere og tilfeldighet. */
	void Reset(int32 Seed);
	/** bChase = false: fiendene vandrer rolig i stedet for aa jage. */
	void Step(float DeltaSeconds, const FVector2f& PlayerPosition, bool bChase);

	/** Hvor mange fiender som skal ha kommet inn etter RunTime sekunder. Monotont voksende. */
	static int32 SpawnedByTime(float RunTime);
	/** Slipper inn det spawnkurven krever. Kalles en gang per rute. */
	void UpdateSpawning(float RunTime, const FVector2f& PlayerPosition);
	/** Etterfyller eller fjerner saa bestanden er Count, spredt utover arenaen. */
	void SetPopulation(int32 Count, const FVector2f& PlayerPosition);
	/** Returnerer false hvis det er fullt. */
	bool AddEnemy(const FVector2f& Position);
	FVector2f PickSpawnPoint(const FVector2f& PlayerPosition);

	/** Indeks til naermeste levende innen Range, ellers INDEX_NONE. */
	int32 FindNearest(const FVector2f& From, float Range) const;
	/** Foerste levende fiende langs Start->End. Knockback er startfart paa dyttet i cm/s. */
	FHordeSimHit HitAlongSegment(const FVector2f& Start, const FVector2f& End, float Radius, float Damage, float Knockback, EHordeEffect Effect = EHordeEffect::None);
	/** Alle levende som beroerer sirkelen og ikke er merket i Struck. Merker dem, saa samme angrep treffer hver fiende en gang. */
	void HitInCircle(const FVector2f& Center, float Radius, float Damage, float Knockback, EHordeEffect Effect, TBitArray<>& Struck, TFunctionRef<void(const FHordeSimHit&)> OnHit);
	/** Skader alle som beroerer strekket, hver fiende hoeyst en gang per Interval, ogsaa naar flere strekk overlapper. Ingen dytt. Gir antall treff. */
	int32 HitTrail(const FVector2f& Start, const FVector2f& End, float Radius, float Damage, float Interval, EHordeEffect Effect);
	/** En puls: alle innenfor faar skade og dytt, og Bonus i tillegg hvis de alt har effekten. Gir antall treff. */
	int32 HitBurst(const FVector2f& Center, float Radius, float Damage, float Bonus, float Knockback, EHordeEffect Effect);
	bool HasEffect(int32 Index, EHordeEffect Effect) const;
	/** Naermeste levende fiende som beroerer spilleren, ellers INDEX_NONE. */
	int32 FindTouching(const FVector2f& PlayerPosition) const;

	/** Alle drap siden forrige ClearDeaths, ogsaa fra effekter. Den som eier horden gir EXP for dem. */
	const TArray<FHordeDeath>& GetDeaths() const { return Deaths; }
	void ClearDeaths() { Deaths.Reset(); }
	/** Sjokkboelgene som har slaatt siden forrige ClearWaves. Bare til tegning, skaden er alt gjort. */
	const TArray<FHordeWave>& GetWaves() const { return StruckWaves; }
	void ClearWaves() { StruckWaves.Reset(); }
	/** Hvor sterke effektene er denne runden: brannskade, skaden fra sjokkboelger og hvor lenge roettene holder. Reset setter 1. */
	void SetEffectStrength(float Strength) { EffectStrength = FMath::Max(0.f, Strength); }
	float GetEffectStrength() const { return EffectStrength; }
	/** Som et treff uten skade. */
	void ApplyEffect(int32 Index, EHordeEffect Effect);

	int32 GetAliveCount() const { return AliveCount; }
	int32 GetKillCount() const { return KillCount; }

	// Indekser 0..Num()-1. Kan inneholde nylig drepte fram til neste Step, sjekk IsAlive.
	int32 Num() const { return Positions.Num(); }
	bool IsAlive(int32 Index) const { return States[Index].Health > 0.f; }
	const FVector2f& GetPosition(int32 Index) const { return Positions[Index]; }
	const FVector2f& GetVelocity(int32 Index) const { return Velocities[Index]; }
	float GetRadius(int32 Index) const { return Radii[Index]; }
	const FHordeEnemyState& GetState(int32 Index) const { return States[Index]; }
	const FHordeEffects& GetEffects(int32 Index) const { return Effects[Index]; }
	const TArray<FHordeDying>& GetDying() const { return Dying; }

private:
	static constexpr float MinSize = 0.88f;
	static constexpr float MaxSize = 1.16f;
	static constexpr float MaxRadius = Hordespill::EnemyRadius * MaxSize;
	// Minst like stor som stoerste kontaktavstand, saa 3x3 ruter alltid holder.
	static constexpr float CellSize = 110.f;
	static constexpr int32 GridWidth = static_cast<int32>(2.f * Hordespill::ArenaHalfSize / CellSize) + 1;

	void SubStep(float H, const FVector2f& PlayerPosition, bool bChase);
	void KeepOutOfPlayerAndInArena(int32 Index, const FVector2f& PlayerPosition);
	/** Legger effekten paa en levende fiende, dytter og skader den. true hvis den doede. Flytter ingen indekser. */
	bool Hurt(int32 Index, const FVector2f& Direction, float Damage, float Knockback, EHordeEffect Effect);
	void Die(int32 Index, bool bFlower);
	/** Brann, sjokkboelger og nedtelling. bDamage = false naar runden er over: effektene toner ut uten aa drepe. */
	void StepEffects(float H, bool bDamage);
	/** Kaller Visit(Index) for alle levende som beroerer sirkelen. */
	template <typename VisitType> void ForEachInCircle(const FVector2f& Center, float Radius, VisitType Visit) const;
	void RemoveDead();
	void ReleaseSlot(int32 Slot);
	void EnsureGrid() const;
	static int32 CellCoord(float Value);

	TArray<FVector2f> Positions;
	TArray<FVector2f> Velocities;
	TArray<FVector2f> Pushes;
	TArray<float> Radii;
	TArray<FHordeEnemyState> States;
	TArray<FHordeEffects> Effects;
	TArray<FHordeDying> Dying;
	TArray<FHordeDeath> Deaths;
	TArray<FHordeWave> StruckWaves;
	/** Slaar i neste steg, saa et angrep er ferdig med aa telle treff foerst. */
	TArray<FHordeWave> PendingWaves;
	TArray<int32> FreeSlots;
	TArray<FVector2f> OldPositions;

	// Rutenett bygget med tellesortering. CellStart[c]..CellStart[c+1] er fiendene i rute c.
	mutable TArray<int32> CellStart;
	mutable TArray<int32> CellCursor;
	mutable TArray<int32> CellItems;
	mutable TArray<FVector2f> CellPositions;
	mutable TArray<float> CellRadii;
	mutable bool bGridDirty = true;

	FRandomStream Random;
	float EffectStrength = 1.f;
	int32 AliveCount = 0;
	int32 KillCount = 0;
	int32 SpawnedTotal = 0;
	int32 ClumpLeft = 0;
	float ClumpAngle = 0.f;
	float Clock = 0.f;
};
