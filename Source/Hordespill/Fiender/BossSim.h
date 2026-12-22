#pragma once

#include "CoreMinimal.h"
#include "BreakSim.h"
#include "EnemyKinds.h"
#include "Math/RandomStream.h"
#include "Templates/Function.h"

class FEnemyShotSim;
class FHordeSim;

/** Det bossen holder paa med. De foerste gjelder The Bellwether, resten Mother Lantern. */
enum class EBossMove : uint8
{
	None,
	Walk,
	/** Sikter. Retningen laases mot slutten. */
	Aim,
	Charge,
	/** Utslitt og ufarlig aa beroere. */
	Pant,
	/** Veltet av spilleren. Gjelder begge bossene. Ligger stille og tar mer skade. */
	Broken,
	/** Reiser seg foer stampet som sender ut ringene. */
	Toll,
	Glide,
	/** Ringer av kuler med en aapning naer spilleren. */
	Fan,
	Spiral,
	/** Kaller paa Skitters. */
	Call,
	Descend,
	/** Landet, moerk og ufarlig aa beroere. */
	Rest,
	Rise
};

/** En ring som vokser langs bakken. Skader bare i selve baandet, og aldri i de to aapningene. */
struct FBossRing
{
	static constexpr float StartRadius = 100.f;
	static constexpr float MaxRadius = 1150.f;
	static constexpr float HalfBand = 28.f;
	/** Halve aapningen, i radianer. */
	static constexpr float GapHalf = 0.46f;

	FVector2f Center = FVector2f(0.f, 0.f);
	float Radius = StartRadius;
	float Speed = 0.f;
	/** Midten av den ene aapningen. Den andre er rett imot. */
	float GapAngle = 0.f;
	/** Sekunder til den starter. */
	float Delay = 0.f;
	/** Har truffet, og kan ikke treffe igjen. */
	bool bSpent = false;

	bool IsGap(float Angle) const;
};

/** Det tegningen og maalerne trenger. */
struct FBossView
{
	/** Count naar ingen boss lever. */
	EHordeKind Kind = EHordeKind::Count;
	EBossMove Move = EBossMove::None;
	/** Sekunder i Move, og hvor lenge den varer. */
	float Time = 0.f;
	float Length = 0.f;
	int32 Slot = INDEX_NONE;
	int32 Round = 0;
	FVector2f Position = FVector2f(0.f, 0.f);
	FVector2f Velocity = FVector2f(0.f, 0.f);
	FVector2f Facing = FVector2f(1.f, 0.f);
	/** 0..1 */
	float Health = 0.f;
	/** Under halvt liv. */
	bool bAngry = false;

	// Aim og Charge.
	FVector2f LaneStart = FVector2f(0.f, 0.f);
	FVector2f LaneDirection = FVector2f(1.f, 0.f);
	float LaneLength = 0.f;
	bool bLocked = false;

	/** Toll: aapningen i foerste ring. Fan: aapningen i neste ring. Spiral: foerste arm ved start. Call: bort fra spilleren. */
	float Angle = 0.f;
	/** Toll: aapningen i andre ring, naar Count er 2. */
	float SecondAngle = 0.f;
	/** Fan: halve aapningen, i radianer. */
	float GapHalf = 0.f;
	/** Spiral: radianer i sekundet, med fortegn. */
	float Spin = 0.f;
	/** Toll: ringer. Fan: kuler i hver ring. Spiral: armer. Call: hvor mange som kommer. */
	int32 Count = 0;
	/** Fan og Spiral: tiden i Move da neste skudd gaar. */
	float NextShot = 0.f;
	float Interval = 0.f;
	int32 ShotsLeft = 0;

	bool IsActive() const { return Kind != EHordeKind::Count; }
	/** Hvor tydelig navnet paa angrepet skal staa, 0..1. Vises kort mens angrepet varsles. */
	float GetAttackNotice() const;
	/** 1 fra start, 2 under halvt liv. */
	int32 GetPhase() const { return bAngry ? 2 : 1; }
	/** Hvor langt i Move, 0..1. */
	float GetProgress() const { return Length > 0.f ? FMath::Clamp(Time / Length, 0.f, 1.f) : 1.f; }
	/** Call: der fiende nummer Index kommer. */
	FVector2f GetCallPoint(int32 Index) const;
};

namespace BossTuning
{
	inline constexpr float Period = 180.f;
	/** Pausen etter en boss foer den neste kan komme. */
	inline constexpr float Rest = 20.f;
	inline constexpr float AnnounceTime = 2.5f;
	inline constexpr float ArriveDistance = 1400.f;
	inline constexpr float HealthPerRound = 0.6f;
	inline constexpr float SpawnScale = 0.45f;
	/** Under saa mye liv er den i siste fase. */
	inline constexpr float AngryHealth = 0.5f;
	inline constexpr float NoticeTime = 1.6f;

	inline constexpr float AimTime = 1.15f;
	inline constexpr float AimAgainTime = 0.95f;
	/** Saa lenge staar retningen fast foer den stormer. */
	inline constexpr float LockTime = 0.4f;
	inline constexpr float ChargeSpeed = 1150.f;
	inline constexpr float ChargeLength = 1500.f;
	inline constexpr float ChargeTouch = 1.4f;
	inline constexpr float TrampleRadius = 215.f;
	/** Varselet paa bakken: halve bredden, og hvor langt forbi enden kroppen naar. */
	inline constexpr float LaneHalf = 235.f;
	inline constexpr float LaneBody = 130.f;
	inline constexpr float PantTime = 0.9f;
	inline constexpr float StunTime = 1.6f;
	inline constexpr float TollTime = 1.f;
	inline constexpr float RingSpeed = 550.f;
	inline constexpr float RingDamage = 18.f;
	inline constexpr float SecondRingDelay = 0.95f;

	inline constexpr float CastTime = 0.8f;
	inline constexpr float OrbRadius = 26.f;
	inline constexpr float OrbDamage = 10.f;
	/** Avstanden fra midten av henne der kulene starter. */
	inline constexpr float OrbStart = 150.f;
	inline constexpr float OrbRange = 1700.f;
	inline constexpr float DescendTime = 0.6f;
	inline constexpr float RestTime = 3.f;
	inline constexpr float RiseTime = 0.5f;
	inline constexpr int32 PatternsPerRest = 3;
	inline constexpr int32 MaxSkitters = 25;
}

/** Hjernene til bossene, og naar de kommer. Bossen selv er en vanlig fiende i FHordeSim. Ren C++. XY i cm. */
class FBossSim
{
public:
	explicit FBossSim(int32 Seed = 1) { Reset(Seed); }

	void Reset(int32 Seed);
	/** Den foerste blir denne, saa mange sekunder ut i runden. Gjelder ogsaa etter Reset. */
	void Force(EHordeKind Kind, float Seconds);
	/** Reglene spilleren har valgt. InPace ganges med farten naar bossen gaar, ikke med angrepene og varslene. InSchedule ganges med naar de vanlige bossene kommer, fra neste Reset. */
	void SetRules(float InPace, float InSchedule) { Pace = FMath::Max(0.f, InPace); Schedule = FMath::Max(0.f, InSchedule); }
	/** Bare denne, saa mange sekunder etter start og etter hver seier. bInOnce gir den bare en gang. Count gir ingen bosser. Gjelder fra neste Reset. */
	void Repeat(EHordeKind Kind, float Seconds, bool bInOnce = false) { StopRepeating(); bRepeat = true; bOnce = bInOnce; RepeatKind = Kind; RepeatTime = Seconds; }
	/** Disse etter hverandre, en gang hver og med vanlig styrke, og etter det ingen flere. Gjelder fra neste Reset. */
	void Line(const TArray<EHordeKind>& Kinds, float First, float Pause) { StopRepeating(); Queue = Kinds; QueueFirst = First; QueuePause = Pause; }
	/** De vanlige bossene igjen. */
	void StopRepeating() { bRepeat = false; bOnce = false; Queue.Reset(); }
	/** Kommer med en gang, uten eget varsel, paa den andre siden av spilleren enn Other. En gang, og etter det ingen flere. */
	void Invite(EHordeKind Kind, int32 Round, float RunTime, const FVector2f& Other);
	/** Neste boss venter til tidligst en pause etter RunTime. */
	void Hold(float RunTime);

	/** En gang per bilde, foer FHordeSim::Step. OnHit(skade, fra) kalles naar en ring naar spilleren, og returnerer true hvis skaden telte. */
	void Step(float DeltaSeconds, float RunTime, const FVector2f& Player, bool bChase, FHordeSim& Sim, FEnemyShotSim& Shots, TFunctionRef<bool(float, const FVector2f&)> OnHit);
	/** Henter sted og liv etter FHordeSim::Step, saa tegningen ikke henger etter. false naar bossen ikke lever lenger. */
	bool Observe(const FHordeSim& Sim);

	const FBossView& GetView() const { return View; }
	/** Linjen som velter bossen. */
	const FBossBreak& GetBreak() const { return Break; }
	const TArray<FBossRing>& GetRings() const { return Rings; }
	/** Hvor mye av den vanlige horden som skal komme inn naa. */
	float GetSpawnScale() const { return View.IsActive() ? BossTuning::SpawnScale : 1.f; }
	/** Styrken paa varselet, 0..1, og hvem det gjelder. */
	float GetAnnouncement(EHordeKind& OutKind) const;
	/** Hvem som kommer neste gang, og naar i runden. false mens en boss lever, for da er ikke tiden kjent. */
	bool GetNext(EHordeKind& OutKind, float& OutRunTime) const;
	/** De som er slaatt i denne runden, i rekkefoelge. */
	const TArray<EHordeKind>& GetDefeated() const { return Defeated; }

private:
	struct FContext
	{
		FHordeSim& Sim;
		FEnemyShotSim& Shots;
		const FVector2f& Player;
		int32 Index;
		FVector2f ToPlayer;
		float Distance;
		float PlayerAngle;
		float Haste;
	};

	int32 FindBoss(const FHordeSim& Sim) const;
	EHordeKind GetKind(int32 Which) const;
	float GetPlannedTime(int32 Which) const;
	void TryArrive(float DeltaSeconds, float RunTime, const FVector2f& Player, FHordeSim& Sim);
	void Calm(FHordeSim& Sim);
	/** Neste Move. Tiden som gikk over, tas med, saa alt varer like lenge ved alle bildefrekvenser. */
	void Enter(EBossMove Move, float Length);

	/** true saa lenge bossen ligger nede. Da gjoer den ingenting annet. */
	bool StepBreak(float DeltaSeconds, const FContext& On);
	void StepBellwether(const FContext& On);
	void AimLane(const FContext& On);
	void StartToll(const FContext& On);
	void StepCharge(const FContext& On);

	void StepLantern(const FContext& On);
	void Glide(const FContext& On, float MostSpeed);
	void StartPattern(const FContext& On);
	void PickFanGap(const FContext& On);
	void FinishPattern();
	void Shoot(const FContext& On, float Angle, float Speed, float Late);

	void StepRings(float DeltaSeconds, const FVector2f& Player, TFunctionRef<bool(float, const FVector2f&)> OnHit);
	/** 1 eller -1: den veien rundt Center det er best plass inne i arenaen. */
	float PickSide(const FVector2f& Center, float Angle, float Offset, float Distance);

	FBossView View;
	FBossBreak Break;
	/** Andelen av livet den hadde forrige gang, 0..1. */
	float LastHealth = 1.f;
	TArray<FBossRing> Rings;
	FRandomStream Random;
	FVector2f LastPlayer = FVector2f(0.f, 0.f);
	EHordeKind FirstKind = EHordeKind::Bellwether;
	/** Negativ naar Force ikke er brukt. */
	float FirstTime = -1.f;
	float Pace = 1.f;
	float Schedule = 1.f;
	bool bRepeat = false;
	bool bOnce = false;
	/** Den ene har kommet og falt. */
	bool bOnceDone = false;
	bool bInvited = false;
	FVector2f OtherPlace = FVector2f(0.f, 0.f);
	EHordeKind RepeatKind = EHordeKind::Count;
	float RepeatTime = 0.f;
	/** Tom naar bossene kommer paa en annen maate. */
	TArray<EHordeKind> Queue;
	float QueueFirst = 0.f;
	float QueuePause = 0.f;
	TArray<EHordeKind> Defeated;
	/** Hvor mange som har falt. */
	int32 Number = 0;
	float NextTime = 0.f;
	/** Sekunder siden varselet begynte, -1 naar det ikke vises. */
	float AnnounceAge = -1.f;
	EHordeKind AnnounceKind = EHordeKind::Count;
	/** Angrep siden forrige hvil, og hvor mange hvil. */
	int32 Attacks = 0;
	int32 Cycles = 0;
	int32 ChargesLeft = 0;
	bool bLaneToEdge = false;
};
