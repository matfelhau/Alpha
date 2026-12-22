#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Fiender/DangerSim.h"
#include "Fiender/EnemyShotSim.h"
#include "Fiender/MonsterLook.h"
#include "Fiender/MonsterSim.h"
#include "Fiender/PatternSim.h"
#include "Fiender/StageSim.h"
#include "Challenges/ChallengeSim.h"
#include "Fiender/TrainingSim.h"
#include "HordeSim.h"
#include "ScrapSim.h"
#include "SteamSim.h"
#include "WildfireSim.h"
#include "Meny/Lag/ReaksjonNavn.h"
#include "Meny/Skadetall.h"
#include "HordeManager.generated.h"

class ABossManager;
class AChestManager;
class AEffectManager;
class UInstancedStaticMeshComponent;

struct FHordeHit
{
	bool bHit = false;
	bool bKilled = false;
	FVector Location = FVector::ZeroVector;
	/** Plassen i GetSim(). Settes i HitInCircle, og gjelder bare mens OnHit kjoerer. */
	int32 Index = INDEX_NONE;
};

/** Hvor mange ganger dette har skjedd i runden. Simuleringen toemmer listene sine hvert bilde, saa lydene leser disse. */
struct FHordeHendelser
{
	uint32 Waves = 0;
	uint32 Echoes = 0;
	uint32 ScrapHits = 0;
};

/** Eier alle fiendene. Ingen actor per fiende: simulering i rene arrayer, tegning med instancing. */
UCLASS()
class HORDESPILL_API AHordeManager : public AActor
{
	GENERATED_BODY()

public:
	AHordeManager();

	// --- Laast grensesnitt, brukes av andre filer ---
	void ResetForRun();
	/** Naermeste levende fiende innen Range. false hvis ingen. */
	bool FindNearest(const FVector& From, float Range, FVector& OutLocation, FVector& OutVelocity) const;
	/** Foerste levende fiende som en kule med Radius treffer langs Start->End (XY). Gir skade og dytt. */
	FHordeHit HitAlongSegment(const FVector& Start, const FVector& End, float Radius, float Damage, float Knockback, EHordeEffect Effect = EHordeEffect::None, EHordeDamage Source = EHordeDamage::Basic);
	/** Alle levende som beroerer sirkelen og ikke er merket i Struck. Se FHordeSim::HitInCircle. */
	void HitInCircle(const FVector& Center, float Radius, float Damage, float Knockback, EHordeEffect Effect, TBitArray<>& Struck, TFunctionRef<void(const FHordeHit&)> OnHit, EHordeDamage Source = EHordeDamage::Basic);
	void HitInCircle(const FVector& Center, float Radius, float Damage, float Knockback, EHordeEffect Effect, TBitArray<>& Struck, FHordeSim::FReaches Reaches, TFunctionRef<void(const FHordeHit&)> OnHit, EHordeDamage Source = EHordeDamage::Basic);
	/** Se FHordeSim::HitTrail og HitBurst. */
	int32 HitTrail(const FVector2f& Start, const FVector2f& End, float Radius, float Damage, float Interval, EHordeEffect Effect, EHordeDamage Source = EHordeDamage::Trail);
	int32 HitBurst(const FVector2f& Center, float Radius, float Damage, float Bonus, float Knockback, EHordeEffect Effect, EHordeDamage Source = EHordeDamage::Burst);
	/** Skaden i denne runden, fordelt paa hva som gjorde den. Se FHordeSim::GetDamageDone. */
	double GetDamageDone(EHordeDamage Source) const { return Sim.GetDamageDone(Source); }
	float GetBiggestHit() const { return Sim.GetBiggestHit(); }
	const FHordeHendelser& GetEvents() const { return Events; }
	/** Blomstene i hagen som brenner naa. */
	int32 GetBurningFlowers() const { return Wildfire.GetBurning().Num(); }
	int32 GetAliveCount() const;
	/** Gaar gjennom hele horden, saa bare en gang i blant. */
	bool IsSurrounding(const FVector& Place) const;
	int32 GetKillCount() const;
	/** Drapene av en type i runden. Summen av typene er GetKillCount. */
	int32 GetKillCount(EHordeKind Kind) const;
	/** Fiender som ble til blomster i runden. */
	int32 GetFlowerCount() const;
	/** Moensteret horden kommer i naa, se FPatternSim. */
	const FPatternView& GetPattern() const { return Patterns.GetView(); }
	/** For ytelsestest: hold bestanden paa Count (etterfyll straks). -1 = vanlig, voksende horde. */
	void SetFixedPopulation(int32 Count);

	/** 1 er vanlig styrke. Gjelder ut runden, ResetForRun setter 1 igjen. Se FHordeSim::SetEffectStrength. */
	void SetEffectStrength(float Strength) { Sim.SetEffectStrength(Strength); }
	float GetEffectStrength() const { return Sim.GetEffectStrength(); }
	/** Vaapenet i grunnangrepene. Se FHordeSim::SetHitBonus. */
	void SetHitBonus(const FHordeHitBonus& Bonus) { Sim.SetHitBonus(Bonus); }
	/** Element nummer to. Se FHordeSim::SetSecondEffect. */
	void SetSecondEffect(EHordeEffect Effect) { Sim.SetSecondEffect(Effect); }
	/** Se FHordeSim::SetAwakening. */
	void SetAwakening(const FHordeAwakening& Awakening) { Sim.SetAwakening(Awakening); }
	/** Hvor mye av den vanlige stroemmen som slipper inn, f.eks. mindre under en bosskamp. ResetForRun setter 1. */
	void SetSpawnScale(float Scale) { Sim.SetSpawnScale(Scale); }
	/** Til bossene. Styr dem foer horden tikker, og ikke hold paa indekser fra en rute til den neste. */
	FHordeSim& GetSim() { return Sim; }
	const FHordeSim& GetSim() const { return Sim; }
	/** Alle fiendekulene. Horden flytter, tegner og lar dem treffe, uansett hvem som skjoet. */
	FEnemyShotSim& GetShots() { return Shots; }
	/** Naermeste magnetiserte fiende, som prosjektilene til spilleren svinger mot. false hvis ingen. */
	bool FindMagnet(const FVector& From, float Range, FVector& OutLocation) const;
	/** Effekter og blomster paa slagfeltet. */
	AEffectManager* GetEffects() const { return Effects; }
	/** Tallene over fiendene, etter valget i Settings. */
	const TArray<FSkadetall>& GetNumbers() const { return Numbers.GetNumbers(); }
	/** Navnene paa reaksjonene som skjer naa. */
	const TArray<FReaksjonsnavn>& GetReactionNames() const { return ReactionNames.GetNames(); }
	/** Skaden per sekund paa Training Ground. */
	float GetDamagePerSecond() const { return Training.GetDamagePerSecond(); }
	/** Hvor farlig horden er naa. */
	const FDangerSim& GetDanger() const { return Danger; }
	/** Nivaaet neste runde starter paa, 1 til 5, og om det stiger underveis. Til vanskeligere runder. Gjelder til det settes paa nytt. */
	void SetDangerStart(int32 Level, bool bClimbs = true) { Danger.SetStart(Level, bClimbs); }
	/** Trinnene i Endless. */
	const FStageSim& GetStages() const { return Stages; }
	/** Hva neste runde skal ha med. Gjelder til det settes paa nytt, saa sett FHordePlan() etterpaa for den vanlige runden. */
	void SetPlan(const FHordePlan& Wanted) { Plan = Wanted; }
	ABossManager* GetBosses() const { return Bosses; }
	AChestManager* GetChests() const { return Chests; }
	/** Om det er noen av typen ute naa. Alltid nei i maalinger med fast bestand. */
	bool IsOut(EHordeKind Kind) const { return FixedPopulation < 0 && !EnemyKinds::IsBoss(Kind) && Kinds[static_cast<int32>(Kind)].UsedSlots > 0; }
	/** De toeffe fiendene i denne ruten, som indekser i GetSim(). */
	const TArray<int32>& GetTough() const { return Tough; }

	virtual void Tick(float DeltaSeconds) override;
	/** Tar med effektene og blomstene, saa de ikke staar igjen bak menyene. */
	virtual void SetActorHiddenInGame(bool bNewHidden) override;

protected:
	virtual void BeginPlay() override;

private:
	/** Slipper EXP og planter blomster for alle drap siden sist, uansett aarsak. */
	void HandleDeaths();
	/** Lar reaksjonene mellom elementene virke, og flytter brannen i hagen. */
	void HandleReactions(float DeltaSeconds, bool bActive);
	/** Lydangrep gjoer hoeyst 4 skade, saa en framtvunget Resonance maa ogsaa det for aa naa fem ladninger. */
	float PickDamage(float Damage) const { return ForcedEffect == EHordeEffect::Resonance ? FMath::Min(Damage, 4.f) : Damage; }
	/** Effekten et treff skal gi, eller den som er tvunget fram med -HordeEffekt. */
	EHordeEffect PickEffect(EHordeEffect Effect) const { return ForcedEffect == EHordeEffect::None ? Effect : ForcedEffect; }
	/** Alle instansene av en kroppsdel. Fast antall per tegneplass. */
	struct FPart
	{
		UInstancedStaticMeshComponent* Mesh = nullptr;
		int32 PerSlot = 1;
		float Glow = 0.f;
		float ChargeGlow = 0.f;
		bool bFlash = false;
		TArray<FTransform> Now;
		TArray<FTransform> Before;
	};

	/** En type fiende med sine egne tegneplasser og sitt eget utseende. Koster ingenting naar ingen av typen er ute. */
	struct FKindDraw
	{
		FPart Parts[MonsterLook::MaxParts];
		int32 NumParts = 0;
		int32 FirstSlot = 0;
		/** En ferdig modell i stedet for grunnformene. Da er den eneste delen. */
		bool bModel = false;
		/** Synlig forrige rute / denne ruten, per tegneplass i blokken. */
		TArray<uint8> WasVisible;
		TArray<uint8> IsVisible;
		int32 UsedSlots = 0;
		int32 LastUsedSlots = 0;
		/** Plassene som oppdateres denne ruten. */
		int32 NumDrawn = 0;
	};

	/** Fast pool av en grunnform. Ubrukte har skala 0. */
	struct FPool
	{
		UInstancedStaticMeshComponent* Mesh = nullptr;
		TArray<FTransform> Transforms;
		TArray<float> Data;
		int32 Used = 0;
		int32 LastUsed = 0;
	};

	UInstancedStaticMeshComponent* MakeMesh(const TCHAR* Name, bool bShadow);
	void SetUpKind(EHordeKind Kind);
	static void SetUpPart(FPart& Part, int32 NumSlots, const FLinearColor& ColorA, const FLinearColor& ColorB);
	static void SetUpPool(FPool& Pool, UInstancedStaticMeshComponent* Mesh, const TCHAR* MeshPath, int32 Count);
	static void Push(FPool& Pool, const FVector& Location, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float Glow);
	static void Flush(FPool& Pool);

	void Draw();
	void DrawEnemies();
	/** Strekene paa bakken foran en Lancer som sikter. */
	void DrawWarnings();
	/** Shifting Horde: merker rundt spilleren som viser hvor de kommer fra, og hvor ringen er aapen. */
	void DrawPattern();
	/** En vinkel paa bakken som peker langs Way. */
	void PushArrow(const FVector& Tip, const FVector& Way, const FLinearColor& Color, float Glow);
	void DrawShots();
	void WriteSlot(EHordeKind Kind, int32 Slot, const FMonsterPose& Pose);
	void SetFlash(EHordeKind Kind, int32 Slot, float Flash);
	/** Farger kroppen etter effektene, saa de synes ogsaa langt unna. Charge faar hornet og kula til aa gloede. */
	void SetTint(EHordeKind Kind, int32 Slot, const FHordeEffects& On, float Charge);

	/** Alle delene til alle typene, MonsterLook::MaxParts per type. Ubrukte er tomme. */
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> PartMeshes;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> WarningMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ShotMesh;

	UPROPERTY() TObjectPtr<AEffectManager> Effects;
	UPROPERTY() TObjectPtr<ABossManager> Bosses;
	/** Den andre bossen i kampene med to. Styres av Bosses. */
	UPROPERTY() TObjectPtr<ABossManager> SecondBoss;
	UPROPERTY() TObjectPtr<AChestManager> Chests;
	EHordeEffect ForcedEffect = EHordeEffect::None;
	bool bEffectOnAll = false;

	FKindDraw Kinds[MonsterLook::NumKinds];
	TArray<int32> Tough;
	FPool Warnings;
	FPool ShotBalls;
	/** Sist opplastede treffblink per plass, saa custom data bare sendes ved endring. */
	TArray<uint8> SentFlash;
	/** Sist opplastede effektfarge og ladning per plass. */
	TArray<uint16> SentTint;

	/** Det HandleDeaths har sett i runden. */
	int32 KillsByKind[EnemyKinds::Num] = {};
	int32 Flowers = 0;
	FHordeSim Sim;
	FSkadetallListe Numbers;
	FReaksjonsliste ReactionNames;
	FMonsterSim Brain;
	FPatternSim Patterns;
	FDangerSim Danger;
	FStageSim Stages;
	FHordePlan Plan;
	/** Reglene i denne runden. */
	FChallenges Rules;
	FTrainingSim Training;
	FEnemyShotSim Shots;
	FScrapSim Scrap;
	FWildfireSim Wildfire;
	FSteamSim Steam;
	FHordeHendelser Events;
	FVector2f PlayerPosition = FVector2f(0.f, 0.f);
	int32 FixedPopulation = -1;
	/** Til pulsen i varslene. */
	float DrawClock = 0.f;
	bool bMixedPopulation = false;
	int32 RunSeed = 1;
	bool bHasTickPrerequisite = false;
};
