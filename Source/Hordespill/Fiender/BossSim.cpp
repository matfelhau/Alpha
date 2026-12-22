#include "BossSim.h"

#include "../HordeSim.h"
#include "EnemyShotSim.h"

namespace
{
	/** Som i FHordeSim: lange hakk gir sakte film. */
	constexpr float BossMaxFrameTime = 0.1f;
	/** Farten i FHordeSim svinger inn med denne raten, saa bossen sklir fart / rate etter at den bremser. */
	constexpr float BossSteerRate = 8.f;
	constexpr float BossAnnounceTail = 1.f;
	constexpr float BossAnnounceFade = 0.35f;

	constexpr float BossWalkTime = 1.6f;
	constexpr float BossWalkFar = 900.f;
	/** Naermere enn dette er stormingen for vanskelig aa gaa unna, saa da stamper den. */
	constexpr float BossTooNearToCharge = 380.f;
	constexpr float BossTollReach = 900.f;
	/** Fra spilleren til aapningen i ringen, i radianer. */
	constexpr float BossTollTurn = 0.95f;
	constexpr float BossSecondTurn = 0.87f;
	/** Saa mye av spilleren maa vaere i baandet. */
	constexpr float BossPlayerCore = 25.f;

	constexpr float BossGlideSpeed = 520.f;
	/** Lenger foran spilleren (+X) enn dette kuttes toppen av henne av bildet. */
	constexpr float BossLanternAhead = 150.f;
	/** Mens hun skyter. Saa sakte at kulene fortsatt er lette aa lese. */
	constexpr float BossCastSpeed = 130.f;
	constexpr float BossGlideRate = 1.6f;
	constexpr float BossCastReach = 1150.f;
	/** Hun holder seg unna kanten, saa hun alltid kan naas naar hun lander. */
	constexpr float BossGlideLimit = Hordespill::ArenaHalfSize - 350.f;

	FVector2f BossDirection(float Radians) { return FVector2f(FMath::Cos(Radians), FMath::Sin(Radians)); }

	/** Korteste vei fra 0, i -pi..pi. */
	float BossWrap(float Radians) { return Radians - UE_TWO_PI * static_cast<float>(FMath::FloorToInt((Radians + UE_PI) / UE_TWO_PI)); }

	float BossOutside(const FVector2f& Point, float Limit)
	{
		return FMath::Max(0.f, FMath::Abs(Point.X) - Limit) + FMath::Max(0.f, FMath::Abs(Point.Y) - Limit);
	}
}

bool FBossRing::IsGap(float Angle) const
{
	const float Off = FMath::Abs(BossWrap(Angle - GapAngle));
	return Off < GapHalf || Off > UE_PI - GapHalf;
}

float FBossView::GetAttackNotice() const
{
	switch (Move)
	{
	case EBossMove::Aim:
	case EBossMove::Toll:
	case EBossMove::Fan:
	case EBossMove::Spiral:
	case EBossMove::Call: break;
	default: return 0.f;
	}
	const float Left = FMath::Min(Length, BossTuning::NoticeTime) - Time;
	return FMath::Clamp(FMath::Min(Time / 0.12f, Left / 0.2f), 0.f, 1.f);
}

FVector2f FBossView::GetCallPoint(int32 Index) const
{
	const float Spread = Count > 1 ? static_cast<float>(Index) / static_cast<float>(Count - 1) - 0.5f : 0.f;
	return LaneStart + BossDirection(Angle + Spread * 3.6f) * (Index % 2 == 0 ? 270.f : 350.f);
}

// --- Naar de kommer ---

void FBossSim::Reset(int32 Seed)
{
	Random.Initialize(Seed);
	View = FBossView();
	Rings.Reset();
	Defeated.Reset();
	Number = 0;
	bOnceDone = false;
	bInvited = false;
	NextTime = Queue.Num() > 0 ? QueueFirst : bRepeat ? RepeatTime : GetPlannedTime(0);
	AnnounceAge = -1.f;
	AnnounceKind = EHordeKind::Count;
}

void FBossSim::Force(EHordeKind Kind, float Seconds)
{
	if (!EnemyKinds::IsBoss(Kind)) { return; }
	FirstKind = Kind;
	FirstTime = FMath::Max(0.f, Seconds);
	if (!bRepeat && Queue.Num() == 0 && Number == 0 && !View.IsActive()) { NextTime = FirstTime; }
}

void FBossSim::Invite(EHordeKind Kind, int32 Round, float RunTime, const FVector2f& Other)
{
	if (View.IsActive() || !EnemyKinds::IsBoss(Kind)) { return; }
	Repeat(Kind, 0.f, true);
	bOnceDone = false;
	bInvited = true;
	OtherPlace = Other;
	Number = 2 * Round;
	NextTime = RunTime;
	AnnounceKind = Kind;
	AnnounceAge = BossTuning::AnnounceTime;
}

void FBossSim::Hold(float RunTime)
{
	if (View.IsActive()) { return; }
	NextTime = FMath::Max(NextTime, RunTime + BossTuning::Rest);
	AnnounceAge = -1.f;
}

EHordeKind FBossSim::GetKind(int32 Which) const
{
	if (Queue.Num() > 0) { return Queue.IsValidIndex(Which) ? Queue[Which] : EHordeKind::Count; }
	if (bOnceDone) { return EHordeKind::Count; }
	if (bRepeat) { return RepeatKind; }
	return Which % 2 == 0 ? FirstKind : EnemyKinds::OtherBoss(FirstKind);
}

float FBossSim::GetPlannedTime(int32 Which) const
{
	return Which == 0 && FirstTime >= 0.f ? FirstTime : BossTuning::Period * Schedule * static_cast<float>(Which + 1);
}

int32 FBossSim::FindBoss(const FHordeSim& Sim) const
{
	if (!View.IsActive() || Sim.GetAliveCount(View.Kind) == 0) { return INDEX_NONE; }
	// Indeksen bytter naar andre doer. Plassen er fast.
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		const FHordeEnemyState& State = Sim.GetState(Index);
		if (State.Kind == View.Kind && State.Slot == View.Slot && Sim.IsAlive(Index)) { return Index; }
	}
	return INDEX_NONE;
}

bool FBossSim::Observe(const FHordeSim& Sim)
{
	const int32 Index = FindBoss(Sim);
	if (Index == INDEX_NONE) { return false; }
	const FHordeEnemyState& State = Sim.GetState(Index);
	View.Position = Sim.GetPosition(Index);
	View.Velocity = Sim.GetVelocity(Index);
	View.Facing = State.Facing;
	View.Health = FMath::Clamp(State.Health / FMath::Max(1.f, State.MaxHealth), 0.f, 1.f);
	View.bAngry = View.Health < BossTuning::AngryHealth;
	return true;
}

bool FBossSim::GetNext(EHordeKind& OutKind, float& OutRunTime) const
{
	if (View.IsActive()) { return false; }
	OutKind = GetKind(Number);
	if (OutKind == EHordeKind::Count) { return false; }
	OutRunTime = NextTime;
	return true;
}

float FBossSim::GetAnnouncement(EHordeKind& OutKind) const
{
	OutKind = AnnounceKind;
	if (AnnounceAge < 0.f) { return 0.f; }
	const float Left = BossTuning::AnnounceTime + BossAnnounceTail - AnnounceAge;
	return FMath::Clamp(FMath::Min(AnnounceAge, Left) / BossAnnounceFade, 0.f, 1.f);
}

void FBossSim::TryArrive(float DeltaSeconds, float RunTime, const FVector2f& Player, FHordeSim& Sim)
{
	using namespace BossTuning;
	const EHordeKind Kind = GetKind(Number);
	if (Kind == EHordeKind::Count || RunTime < NextTime - AnnounceTime) { return; }
	if (AnnounceAge < 0.f || AnnounceKind != Kind)
	{
		AnnounceAge = 0.f;
		AnnounceKind = Kind;
		return;
	}
	if (AnnounceAge < AnnounceTime || RunTime < NextTime) { return; }

	const float Limit = Hordespill::ArenaHalfSize - EnemyKinds::Get(Kind).Radius;
	const FVector2f Across = Player - OtherPlace;
	const float Start = bInvited ? FMath::Atan2(Across.Y, Across.X) : Random.FRand() * UE_TWO_PI;
	FVector2f Point(0.f, 0.f);
	float Least = 1.e9f;
	for (int32 Try = 0; Try < 24 && Least > 0.f; ++Try)
	{
		const FVector2f Candidate = Player + BossDirection(Start + UE_TWO_PI * static_cast<float>(Try) / 24.f) * ArriveDistance;
		const float Outside = BossOutside(Candidate, Limit);
		if (Outside < Least)
		{
			Least = Outside;
			Point = Candidate;
		}
	}
	// Fullt: proev igjen neste bilde.
	if (!Sim.AddEnemy(Point, Kind)) { return; }

	const int32 Index = Sim.Num() - 1;
	FHordeEnemyState& State = Sim.EditState(Index);
	View = FBossView();
	View.Kind = Kind;
	View.Slot = State.Slot;
	View.Round = Queue.Num() > 0 ? 0 : Number / 2;
	State.MaxHealth *= BreakRules::BossHealth * (1.f + HealthPerRound * static_cast<float>(View.Round));
	State.Health = State.MaxHealth;
	State.Facing = (Player - Point).GetSafeNormal();
	Break.Reset();
	LastHealth = 1.f;
	Attacks = 0;
	Cycles = 0;
	ChargesLeft = 0;
	if (Kind == EHordeKind::Bellwether) { Enter(EBossMove::Walk, BossWalkTime); }
	else { Enter(EBossMove::Glide, BossWalkTime); }
	Observe(Sim);
}

void FBossSim::Calm(FHordeSim& Sim)
{
	Rings.Reset();
	AnnounceAge = -1.f;
	const int32 Index = FindBoss(Sim);
	if (Index == INDEX_NONE) { return; }
	FHordeEnemyState& State = Sim.EditState(Index);
	State.bDriven = false;
	State.bThroughPlayer = false;
	State.TouchScale = 1.f;
	State.HurtScale = 1.f;
	State.Drive = FVector2f(0.f, 0.f);
	View.Move = View.Kind == EHordeKind::Bellwether ? EBossMove::Walk : EBossMove::Glide;
	View.Time = 0.f;
	View.Length = BossWalkTime;
	View.bLocked = false;
}

void FBossSim::Enter(EBossMove Move, float Length)
{
	View.Time = View.Move == EBossMove::None ? 0.f : FMath::Clamp(View.Time - View.Length, 0.f, BossMaxFrameTime);
	View.Move = Move;
	View.Length = Length;
	View.bLocked = false;
}

// --- Per bilde ---

void FBossSim::Step(float DeltaSeconds, float RunTime, const FVector2f& Player, bool bChase, FHordeSim& Sim, FEnemyShotSim& Shots, TFunctionRef<bool(float, const FVector2f&)> OnHit)
{
	if (!bChase)
	{
		Calm(Sim);
		return;
	}
	if (!(DeltaSeconds > 0.f)) { return; }
	const float Frame = FMath::Min(DeltaSeconds, BossMaxFrameTime);
	if (AnnounceAge >= 0.f)
	{
		AnnounceAge += Frame;
		if (View.IsActive() && AnnounceAge > BossTuning::AnnounceTime + BossAnnounceTail) { AnnounceAge = -1.f; }
	}

	if (View.IsActive() && !Observe(Sim))
	{
		// Falt. Alt den har satt i gang, slukner med den.
		Defeated.Add(View.Kind);
		if (View.Kind == EHordeKind::MotherLantern) { Shots.Reset(); }
		Rings.Reset();
		View = FBossView();
		AnnounceAge = -1.f;
		++Number;
		bOnceDone = bOnce;
		if (Queue.Num() > 0) { NextTime = RunTime + QueuePause; }
		else { NextTime = bRepeat ? RunTime + RepeatTime + BossTuning::AnnounceTime : FMath::Max(GetPlannedTime(Number), RunTime + BossTuning::Rest); }
	}
	if (!View.IsActive())
	{
		LastPlayer = Player;
		TryArrive(Frame, RunTime, Player, Sim);
		return;
	}

	StepRings(Frame, Player, OnHit);

	FContext On{ Sim, Shots, Player, FindBoss(Sim), FVector2f(1.f, 0.f), 0.f, 0.f, 1.f };
	const FVector2f Offset = Player - View.Position;
	On.Distance = Offset.Size();
	On.ToPlayer = On.Distance > 1.f ? Offset / On.Distance : View.Facing;
	On.PlayerAngle = FMath::Atan2(On.ToPlayer.Y, On.ToPlayer.X);
	// Litt raskere for hver gang den kommer tilbake, men aldri mer enn spilleren kan svare paa.
	On.Haste = 1.f + 0.06f * static_cast<float>(FMath::Min(View.Round, 3));
	FHordeEnemyState& State = Sim.EditState(On.Index);
	State.bDriven = true;
	State.bThroughPlayer = false;
	State.TouchScale = 1.f;
	State.HurtScale = 1.f;
	State.Drive = FVector2f(0.f, 0.f);
	State.Aim = On.ToPlayer;
	if (StepBreak(Frame, On)) { return; }

	// Roettene stopper stormingen, men den fortsetter naar de slipper.
	const bool bHeld = View.Move == EBossMove::Charge && Sim.GetEffects(On.Index).Root > 0.f;
	if (!bHeld) { View.Time += Frame; }
	if (View.Kind == EHordeKind::Bellwether) { StepBellwether(On); }
	else { StepLantern(On); }
}

bool FBossSim::StepBreak(float DeltaSeconds, const FContext& On)
{
	const float Lost = LastHealth - View.Health;
	LastHealth = View.Health;
	if (Break.Step(DeltaSeconds, Lost, On.Distance - EnemyKinds::Get(View.Kind).Radius))
	{
		// Angrepet den holdt paa med, er borte. Ringer og kuler som alt er ute, gaar sin vei.
		Rings.RemoveAll([](const FBossRing& Ring) { return Ring.Delay > 0.f; });
		View.ShotsLeft = 0;
		ChargesLeft = 0;
		if (Attacks >= BossTuning::PatternsPerRest && View.Kind == EHordeKind::MotherLantern)
		{
			Attacks = 0;
			++Cycles;
		}
		View.Time = 0.f;
		View.Length = 0.f;
		Enter(EBossMove::Broken, BreakRules::BrokenTime);
	}
	if (View.Move != EBossMove::Broken) { return false; }
	if (!Break.IsBroken())
	{
		if (View.Kind == EHordeKind::Bellwether) { Enter(EBossMove::Walk, BossWalkTime / On.Haste); }
		else { Enter(EBossMove::Rise, BossTuning::RiseTime); }
		return false;
	}
	View.Time = BreakRules::BrokenTime * (1.f - Break.GetShown());
	FHordeEnemyState& State = On.Sim.EditState(On.Index);
	State.TouchScale = 0.f;
	State.HurtScale = BreakRules::HurtScale;
	State.Aim = View.Facing;
	return true;
}

float FBossSim::PickSide(const FVector2f& Center, float Angle, float Offset, float Distance)
{
	const float Limit = Hordespill::ArenaHalfSize - Hordespill::PlayerRadius;
	const float Left = BossOutside(Center + BossDirection(Angle + Offset) * Distance, Limit);
	const float Right = BossOutside(Center + BossDirection(Angle - Offset) * Distance, Limit);
	if (Left == Right) { return Random.FRand() < 0.5f ? 1.f : -1.f; }
	return Left < Right ? 1.f : -1.f;
}

void FBossSim::StepRings(float DeltaSeconds, const FVector2f& Player, TFunctionRef<bool(float, const FVector2f&)> OnHit)
{
	constexpr float Reach = FBossRing::HalfBand + BossPlayerCore;
	for (int32 Index = Rings.Num() - 1; Index >= 0; --Index)
	{
		FBossRing& Ring = Rings[Index];
		const float Moved = FMath::Max(0.f, DeltaSeconds - Ring.Delay);
		Ring.Delay = FMath::Max(0.f, Ring.Delay - DeltaSeconds);
		if (Moved <= 0.f) { continue; }
		// Avstanden til baandet foer og etter, saa ringen ikke hopper over spilleren i et hakk.
		const float Before = (LastPlayer - Ring.Center).Size() - Ring.Radius;
		Ring.Radius += Ring.Speed * Moved;
		const FVector2f Offset = Player - Ring.Center;
		const float After = Offset.Size() - Ring.Radius;
		const bool bTouches = FMath::Min(Before, After) <= Reach && FMath::Max(Before, After) >= -Reach;
		if (bTouches && !Ring.bSpent && !Ring.IsGap(FMath::Atan2(Offset.Y, Offset.X))) { Ring.bSpent = OnHit(BossTuning::RingDamage, Ring.Center); }
		if (Ring.Radius >= FBossRing::MaxRadius) { Rings.RemoveAt(Index, EAllowShrinking::No); }
	}
	LastPlayer = Player;
}

// --- The Bellwether ---

void FBossSim::StepBellwether(const FContext& On)
{
	using namespace BossTuning;
	FHordeEnemyState& State = On.Sim.EditState(On.Index);
	const bool bDone = View.Time >= View.Length;
	switch (View.Move)
	{
	case EBossMove::Walk:
	{
		// Setter opp farten naar spilleren er langt unna.
		const float Hurry = FMath::Clamp((On.Distance - BossWalkFar) / 600.f, 0.f, 1.f);
		State.Drive = On.ToPlayer * (EnemyKinds::Get(View.Kind).Speed * (1.f + 0.9f * Hurry) * On.Haste * Pace);
		if (!bDone || (On.Distance > ChargeLength - 250.f && View.Time < View.Length + 4.f)) { break; }
		if (On.Distance < BossTooNearToCharge || (Attacks % 3 == 2 && On.Distance < BossTollReach)) { StartToll(On); }
		else
		{
			ChargesLeft = View.bAngry ? 2 : 1;
			Enter(EBossMove::Aim, AimTime / On.Haste);
			AimLane(On);
		}
		++Attacks;
		break;
	}
	case EBossMove::Aim:
		if (View.Time < View.Length - LockTime) { AimLane(On); }
		else { View.bLocked = true; }
		State.Aim = View.LaneDirection;
		if (!bDone) { break; }
		Enter(EBossMove::Charge, View.LaneLength / ChargeSpeed + 0.8f);
		StepCharge(On);
		break;
	case EBossMove::Charge: StepCharge(On); break;
	case EBossMove::Pant:
		State.TouchScale = 0.f;
		State.Aim = View.LaneDirection;
		if (bDone) { Enter(EBossMove::Walk, (View.bAngry ? 1.f : BossWalkTime) / On.Haste); }
		break;
	case EBossMove::Toll:
	{
		if (!bDone) { break; }
		FBossRing Ring;
		Ring.Center = View.Position;
		Ring.Speed = RingSpeed * On.Haste;
		Ring.GapAngle = View.Angle;
		Ring.Radius += Ring.Speed * (View.Time - View.Length);
		Rings.Add(Ring);
		if (View.Count > 1)
		{
			Ring.Radius = FBossRing::StartRadius;
			Ring.GapAngle = View.SecondAngle;
			Ring.Delay = FMath::Max(0.f, SecondRingDelay - (View.Time - View.Length));
			Rings.Add(Ring);
		}
		// Ringen faar gaa sin vei foer neste angrep.
		Enter(EBossMove::Walk, BossWalkTime + 0.4f * static_cast<float>(View.Count));
		break;
	}
	default: Enter(EBossMove::Walk, BossWalkTime); break;
	}
}

void FBossSim::AimLane(const FContext& On)
{
	View.LaneStart = View.Position;
	View.LaneDirection = On.ToPlayer;
	// Veien slutter ved kanten av arenaen.
	const float Limit = Hordespill::ArenaHalfSize - On.Sim.GetRadius(On.Index);
	float Free = BossTuning::ChargeLength;
	bLaneToEdge = false;
	for (const FVector2f& Axis : { FVector2f(View.Position.X, On.ToPlayer.X), FVector2f(View.Position.Y, On.ToPlayer.Y) })
	{
		if (FMath::Abs(Axis.Y) < 0.001f) { continue; }
		const float Room = FMath::Max(0.f, (Limit - Axis.X * FMath::Sign(Axis.Y)) / FMath::Abs(Axis.Y));
		if (Room >= Free) { continue; }
		Free = Room;
		bLaneToEdge = true;
	}
	View.LaneLength = Free;
}

void FBossSim::StepCharge(const FContext& On)
{
	using namespace BossTuning;
	FHordeEnemyState& State = On.Sim.EditState(On.Index);
	const FVector2f Offset = View.Position - View.LaneStart;
	const float Travelled = Offset.X * View.LaneDirection.X + Offset.Y * View.LaneDirection.Y;
	const float Goal = bLaneToEdge ? View.LaneLength - 4.f : View.LaneLength - ChargeSpeed / BossSteerRate;
	State.Aim = View.LaneDirection;
	if (Travelled < Goal && View.Time < View.Length)
	{
		State.Drive = View.LaneDirection * ChargeSpeed;
		State.bThroughPlayer = true;
		State.TouchScale = ChargeTouch;
		// Tar horden med seg. Det er dette spilleren skal utnytte.
		if (On.Sim.GetEffects(On.Index).Root <= 0.f)
		{
			On.Sim.Trample(View.Position + View.LaneDirection * 30.f, TrampleRadius, 1000.f, 900.f, View.Slot);
		}
		return;
	}

	--ChargesLeft;
	View.Time = View.Length;
	// Smeller den i kanten, er den ute av spill en stund, og den neste stormingen er borte.
	if (bLaneToEdge && Travelled >= Goal) { Enter(EBossMove::Pant, StunTime); }
	else if (ChargesLeft > 0) { Enter(EBossMove::Aim, AimAgainTime / On.Haste); }
	else { Enter(EBossMove::Pant, PantTime); }
	if (View.Move == EBossMove::Pant) { State.TouchScale = 0.f; }
	else { AimLane(On); }
}

void FBossSim::StartToll(const FContext& On)
{
	Enter(EBossMove::Toll, BossTuning::TollTime);
	const float Reach = FMath::Max(On.Distance, 300.f);
	View.Angle = On.PlayerAngle + BossTollTurn * PickSide(View.Position, On.PlayerAngle, BossTollTurn, Reach);
	View.SecondAngle = View.Angle + BossSecondTurn * PickSide(View.Position, View.Angle, BossSecondTurn, Reach);
	View.Count = View.bAngry ? 2 : 1;
}

// --- Mother Lantern ---

void FBossSim::StepLantern(const FContext& On)
{
	using namespace BossTuning;
	FHordeEnemyState& State = On.Sim.EditState(On.Index);
	const bool bDone = View.Time >= View.Length;
	switch (View.Move)
	{
	case EBossMove::Glide:
		Glide(On, BossGlideSpeed * Pace);
		if (bDone && ((On.Distance < BossCastReach && View.Position.X - On.Player.X < BossLanternAhead) || View.Time > View.Length + 3.f)) { StartPattern(On); }
		break;
	case EBossMove::Fan:
		Glide(On, BossCastSpeed);
		while (View.ShotsLeft > 0 && View.Time >= View.NextShot)
		{
			// Jevnt fordelt fra den ene siden av aapningen til den andre.
			const float Arc = UE_TWO_PI - 2.f * View.GapHalf;
			for (int32 Orb = 0; Orb < View.Count; ++Orb)
			{
				Shoot(On, View.Angle + View.GapHalf + Arc * static_cast<float>(Orb) / static_cast<float>(View.Count - 1), 300.f * On.Haste, View.Time - View.NextShot);
			}
			--View.ShotsLeft;
			View.NextShot += View.Interval;
			PickFanGap(On);
		}
		if (bDone) { FinishPattern(); }
		break;
	case EBossMove::Spiral:
		Glide(On, BossCastSpeed);
		while (View.ShotsLeft > 0 && View.Time >= View.NextShot)
		{
			for (int32 Arm = 0; Arm < View.Count; ++Arm)
			{
				Shoot(On, View.Angle + View.Spin * (View.NextShot - CastTime) + UE_TWO_PI * static_cast<float>(Arm) / static_cast<float>(View.Count), 250.f * On.Haste, View.Time - View.NextShot);
			}
			--View.ShotsLeft;
			View.NextShot += View.Interval;
		}
		if (bDone) { FinishPattern(); }
		break;
	case EBossMove::Call:
		if (!bDone) { break; }
		for (int32 Index = 0; Index < View.Count; ++Index) { On.Sim.AddEnemy(View.GetCallPoint(Index), EHordeKind::Skitter); }
		FinishPattern();
		break;
	case EBossMove::Descend:
		State.TouchScale = 0.f;
		if (bDone) { Enter(EBossMove::Rest, RestTime); }
		break;
	case EBossMove::Rest:
		State.TouchScale = 0.f;
		// Vifter ikke etter spilleren mens hun hviler.
		State.Aim = View.Facing;
		if (bDone) { Enter(EBossMove::Rise, RiseTime); }
		break;
	case EBossMove::Rise:
		State.TouchScale = 0.f;
		if (bDone) { Enter(EBossMove::Glide, 0.8f / On.Haste); }
		break;
	default: Enter(EBossMove::Glide, BossWalkTime); break;
	}
}

void FBossSim::Glide(const FContext& On, float MostSpeed)
{
	// Beste sted rundt spilleren: ikke langt aa fly, inne i arenaen, og helst paa siden. Hun er saa hoey at toppen forsvinner ut av bildet mot +X.
	constexpr int32 Places = 24;
	const float Now = On.PlayerAngle + UE_PI;
	FVector2f Best = View.Position;
	float Least = 1.e9f;
	for (int32 Place = 0; Place < Places; ++Place)
	{
		const float Turn = UE_TWO_PI * static_cast<float>(Place) / static_cast<float>(Places) - UE_PI;
		const FVector2f Out = BossDirection(Now + Turn);
		const FVector2f Point = On.Player + Out * (540.f - 140.f * FMath::Max(0.f, Out.X) - 60.f * FMath::Max(0.f, -Out.X));
		const float Cost = FMath::Abs(Turn) + 3.f * FMath::Max(0.f, Out.X) + 1.2f * FMath::Max(0.f, -Out.X) + 0.02f * BossOutside(Point, BossGlideLimit);
		if (Cost < Least)
		{
			Least = Cost;
			Best = Point;
		}
	}
	const FVector2f Wanted = (Best - View.Position) * BossGlideRate;
	const float Speed = Wanted.Size();
	// Svinger litt fram og tilbake, saa hun aldri henger helt stille i lufta.
	const FVector2f Sway = FVector2f(-On.ToPlayer.Y, On.ToPlayer.X) * (0.17f * MostSpeed * FMath::Sin(View.Time * 2.2f));
	On.Sim.EditState(On.Index).Drive = (Speed > MostSpeed ? Wanted * (MostSpeed / Speed) : Wanted) + Sway;
}

void FBossSim::StartPattern(const FContext& On)
{
	using namespace BossTuning;
	const bool bCall = Attacks == PatternsPerRest - 1 && On.Sim.GetAliveCount(EHordeKind::Skitter) < MaxSkitters;
	const bool bSpiral = !bCall && Attacks == (Cycles % 2 == 0 ? 1 : 0);
	++Attacks;
	View.LaneStart = View.Position;
	if (bCall)
	{
		Enter(EBossMove::Call, 1.f);
		View.Count = View.bAngry ? 10 : 8;
		View.Angle = On.PlayerAngle + UE_PI;
		return;
	}
	if (bSpiral)
	{
		// Armene gaar rundt saa sakte at spilleren rekker aa foelge aapningen mellom dem.
		View.Count = View.bAngry ? 6 : 5;
		View.Interval = View.bAngry ? 0.18f : 0.22f;
		View.ShotsLeft = View.bAngry ? 22 : 16;
		View.Spin = View.bAngry ? 0.5f : 0.38f;
		const float Shooting = View.Interval * static_cast<float>(View.ShotsLeft - 1);
		Enter(EBossMove::Spiral, CastTime + Shooting + 0.3f);
		View.Spin *= PickSide(View.Position, On.PlayerAngle, View.Spin * Shooting, On.Distance);
		View.Angle = On.PlayerAngle + UE_PI / static_cast<float>(View.Count);
	}
	else
	{
		View.Count = View.bAngry ? 34 : 28;
		View.Interval = (View.bAngry ? 0.85f : 0.95f) / On.Haste;
		View.ShotsLeft = View.bAngry ? 3 : 2;
		View.GapHalf = View.bAngry ? 0.4f : 0.46f;
		Enter(EBossMove::Fan, CastTime + View.Interval * static_cast<float>(View.ShotsLeft - 1) + 0.3f);
		PickFanGap(On);
	}
	View.NextShot = CastTime;
}

void FBossSim::PickFanGap(const FContext& On)
{
	const float Turn = View.bAngry ? 0.5f : 0.42f;
	View.Angle = On.PlayerAngle + Turn * PickSide(View.Position, On.PlayerAngle, Turn, On.Distance);
}

void FBossSim::FinishPattern()
{
	if (Attacks < BossTuning::PatternsPerRest)
	{
		Enter(EBossMove::Glide, View.bAngry ? 1.f : BossWalkTime);
		return;
	}
	Attacks = 0;
	++Cycles;
	Enter(EBossMove::Descend, BossTuning::DescendTime);
}

void FBossSim::Shoot(const FContext& On, float Angle, float Speed, float Late)
{
	const FVector2f Out = BossDirection(Angle);
	FEnemyShot Shot;
	Shot.Position = View.Position + Out * (BossTuning::OrbStart + Speed * Late);
	Shot.Velocity = Out * Speed;
	Shot.Radius = BossTuning::OrbRadius;
	Shot.Damage = BossTuning::OrbDamage;
	Shot.Kind = View.Kind;
	Shot.Life = BossTuning::OrbRange / Speed - Late;
	// Er det fullt, blir moensteret bare glisnere.
	On.Shots.Add(Shot);
}
