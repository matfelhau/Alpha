#include "MonsterSim.h"

namespace MonsterSimPriv
{
	// Verdiene i FHordeEnemyState::Mode. Alle starter paa 0. ModeTime er sekunder igjen.
	enum ELancerMode : uint8 { LancerApproach, LancerAim, LancerStorm, LancerTired };
	enum EWispMode : uint8 { WispNew, WispGlide, WispCharge };
	/** Lampwisp kretser andre veien. Ligger oppaa verdien i Mode. */
	constexpr uint8 WispOtherWay = 0x80;

	/** Lengre bilder gaar i sakte film i FHordeSim ogsaa. */
	constexpr float MaxFrameTime = 0.1f;

	FVector2f Turned(const FVector2f& Vector, float Radians)
	{
		const float C = FMath::Cos(Radians);
		const float S = FMath::Sin(Radians);
		return FVector2f(Vector.X * C - Vector.Y * S, Vector.X * S + Vector.Y * C);
	}

	/** Plass igjen foer veggen, negativ naar den er kommet for langt ut. */
	float RoomToWall(float Position) { return Hordespill::ArenaHalfSize - 150.f - FMath::Abs(Position); }

	/** Demper farten ut mot veggene. */
	FVector2f SlowAtWall(const FVector2f& Position, FVector2f Speed)
	{
		if (Speed.X * Position.X > 0.f) { Speed.X *= FMath::Clamp(RoomToWall(Position.X) / MonsterRules::WispWall, 0.f, 1.f); }
		if (Speed.Y * Position.Y > 0.f) { Speed.Y *= FMath::Clamp(RoomToWall(Position.Y) / MonsterRules::WispWall, 0.f, 1.f); }
		return Speed;
	}

	/** Rolig inn igjen etter et dytt ut mot veggen. */
	float BackFromWall(float Position)
	{
		return FMath::Clamp(RoomToWall(Position) * 2.f, -120.f, 0.f) * (Position >= 0.f ? 1.f : -1.f);
	}
}

float FMonsterSim::SeenDistance(const FVector2f& Offset)
{
	const float X = Offset.X < 0.f ? Offset.X * MonsterRules::BehindScale : Offset.X;
	return FMath::Sqrt(X * X + Offset.Y * Offset.Y);
}

bool FMonsterSim::IsAiming(const FHordeEnemyState& State) { return State.Kind == EHordeKind::Lancer && State.Mode == MonsterSimPriv::LancerAim; }
bool FMonsterSim::IsStorming(const FHordeEnemyState& State) { return State.Kind == EHordeKind::Lancer && State.Mode == MonsterSimPriv::LancerStorm; }
bool FMonsterSim::IsTired(const FHordeEnemyState& State) { return State.Kind == EHordeKind::Lancer && State.Mode == MonsterSimPriv::LancerTired; }

float FMonsterSim::GetCharge(const FHordeEnemyState& State)
{
	if (IsAiming(State)) { return FMath::Clamp(1.f - State.ModeTime / MonsterRules::LancerAimTime, 0.f, 1.f); }
	if (IsStorming(State)) { return 1.f; }
	const bool bCharging = State.Kind == EHordeKind::Lampwisp && (State.Mode & ~MonsterSimPriv::WispOtherWay) == MonsterSimPriv::WispCharge;
	return bCharging ? FMath::Clamp(1.f - State.ModeTime / MonsterRules::WispChargeTime, 0.f, 1.f) : 0.f;
}

void FMonsterSim::Reset()
{
	PlayerVelocity = FVector2f(0.f, 0.f);
	bHasLastPlayer = false;
	NumAiming = 0;
	AimPause = 0.f;
	ShotPause = 0.f;
}

void FMonsterSim::Step(float Dt, const FVector2f& Player, FHordeSim& Horde, FEnemyShotSim& Shots, bool bChase)
{
	if (!(Dt > 0.f)) { return; }
	const float Moved = Dt;
	Dt = FMath::Min(Dt, MonsterSimPriv::MaxFrameTime);
	if (bHasLastPlayer) { PlayerVelocity += ((Player - LastPlayer) / Moved - PlayerVelocity) * (1.f - FMath::Exp(-4.f * Dt)); }
	LastPlayer = Player;
	bHasLastPlayer = true;
	AimPause = FMath::Max(0.f, AimPause - Dt);
	ShotPause = FMath::Max(0.f, ShotPause - Dt);

	int32 StillAiming = 0;
	for (int32 Index = 0; Index < Horde.Num(); ++Index)
	{
		const EHordeKind Kind = Horde.GetState(Index).Kind;
		if (Kind == EHordeKind::Gloamling || EnemyKinds::IsBoss(Kind) || !Horde.IsAlive(Index)) { continue; }
		FHordeEnemyState& State = Horde.EditState(Index);
		State.TouchScale = 1.f;
		State.HurtScale = 1.f;
		State.bThroughPlayer = false;
		if (!bChase)
		{
			State.bDriven = false;
			State.Mode = 0;
			State.ModeTime = 0.f;
			State.Aim = FVector2f(0.f, 0.f);
			continue;
		}

		FView View;
		View.Position = Horde.GetPosition(Index);
		// Bare flokkdyrene lar seg lokke. De andre sikter og varsler mot spilleren som foer.
		const FVector2f ToPlayer = (Kind == EHordeKind::Skitter ? Horde.GetTarget(View.Position, Player) : Player) - View.Position;
		View.Distance = FMath::Sqrt(ToPlayer.SizeSquared());
		View.Toward = View.Distance > 1.f ? ToPlayer / View.Distance : State.Facing;
		View.Seen = SeenDistance(ToPlayer * -1.f);
		View.Speed = EnemyKinds::Get(Kind).Speed * State.SpeedScale * Horde.GetPace();
		View.bRooted = Horde.GetEffects(Index).Root > 0.f;
		State.bDriven = true;
		switch (Kind)
		{
		case EHordeKind::Skitter: StepSkitter(State, View); break;
		case EHordeKind::Thornback: StepThornback(State, View, Player); break;
		case EHordeKind::Lancer: StepLancer(Dt, State, View, Horde.GetVelocity(Index).Size()); break;
		case EHordeKind::Lampwisp: StepLampwisp(Dt, State, View, Shots); break;
		default: break;
		}
		if (IsAiming(State)) { ++StillAiming; }
	}
	NumAiming = StillAiming;
}

void FMonsterSim::StepSkitter(FHordeEnemyState& State, const FView& View)
{
	using namespace MonsterRules;
	const float Weave = WeaveAngle * FMath::Clamp((View.Distance - WeaveEnd) / 300.f, 0.f, 1.f);
	// Nesten samme takt i hele flokken, saa den ser ut som en stim.
	State.Drive = MonsterSimPriv::Turned(View.Toward, Weave * FMath::Sin(State.Age * WeaveRate + State.Variation * 2.f)) * View.Speed;
}

void FMonsterSim::StepThornback(FHordeEnemyState& State, const FView& View, const FVector2f& Player) const
{
	// Sikter foran en spiller som loeper, saa den blir en vegg aa gaa rundt og ikke en hale. Rett paa naar den er naer.
	const float Lead = MonsterRules::LeadTime * FMath::Clamp((View.Distance - 300.f) / 900.f, 0.f, 1.f);
	const FVector2f Ahead = Player + PlayerVelocity * Lead - View.Position;
	const float Length = FMath::Sqrt(Ahead.SizeSquared());
	State.Drive = (Length > 50.f ? Ahead / Length : View.Toward) * View.Speed;
}

void FMonsterSim::StepLancer(float Dt, FHordeEnemyState& State, const FView& View, float ActualSpeed)
{
	using namespace MonsterRules;
	using namespace MonsterSimPriv;
	const FVector2f Still(0.f, 0.f);
	State.ModeTime -= Dt;

	// Roettene avbryter siktet, og stopper den midt i stormen.
	if (View.bRooted && State.Mode == LancerAim) { State.Mode = LancerApproach; State.ModeTime = 0.5f; }
	if (View.bRooted && State.Mode == LancerStorm) { State.Mode = LancerTired; State.ModeTime = LancerTiredTime; }

	if (State.Mode == LancerAim)
	{
		State.Drive = Still;
		if (State.ModeTime > LancerLockTime)
		{
			// Lengden paa Aim er hvor langt den kommer til aa storme.
			State.Aim = View.Toward * (View.Distance + LancerPast);
			if (View.Seen > LancerGiveUp) { State.Mode = LancerApproach; State.ModeTime = 0.f; }
		}
		else if (State.ModeTime <= 0.f)
		{
			State.Mode = LancerStorm;
			State.ModeTime += State.Aim.Size() / LancerStormSpeed;
		}
	}
	else if (State.Mode == LancerStorm)
	{
		// Veggen stopper den ogsaa. Den foerste biten brukes til aa komme opp i fart.
		const bool bStopped = State.Aim.Size() / LancerStormSpeed - State.ModeTime > 0.35f && ActualSpeed < LancerStormSpeed * 0.25f;
		if (State.ModeTime <= 0.f || bStopped)
		{
			State.Mode = LancerTired;
			State.ModeTime = FMath::Min(State.ModeTime, 0.f) + LancerTiredTime;
		}
	}
	else if (State.Mode == LancerTired)
	{
		if (State.ModeTime <= 0.f)
		{
			State.Mode = LancerApproach;
			State.ModeTime = 0.6f + 1.2f * State.Variation;
		}
	}

	if (State.Mode == LancerApproach)
	{
		State.ModeTime = FMath::Max(0.f, State.ModeTime);
		if (!View.bRooted && State.ModeTime <= 0.f && View.Seen <= LancerAimRange && NumAiming < LancerMaxAiming && AimPause <= 0.f)
		{
			State.Mode = LancerAim;
			State.ModeTime = LancerAimTime;
			State.Drive = Still;
			State.Aim = View.Toward * (View.Distance + LancerPast);
			++NumAiming;
			AimPause = LancerAimGap;
			return;
		}
		State.Aim = View.Toward;
		if (View.Seen > LancerWait + LancerWaitSpread * State.Variation) { State.Drive = View.Toward * View.Speed; }
		else if (View.Seen < LancerTooClose) { State.Drive = View.Toward * (-0.7f * View.Speed); }
		else { State.Drive = Still; }
	}
	else if (State.Mode == LancerStorm)
	{
		State.Drive = State.Aim * (LancerStormSpeed / FMath::Max(1.f, State.Aim.Size()));
		State.bThroughPlayer = true;
		State.TouchScale = LancerStormTouch;
	}
	else if (State.Mode == LancerTired)
	{
		State.Drive = Still;
		State.HurtScale = LancerTiredHurt;
	}
}

void FMonsterSim::StepLampwisp(float Dt, FHordeEnemyState& State, const FView& View, FEnemyShotSim& Shots)
{
	using namespace MonsterRules;
	using namespace MonsterSimPriv;
	uint8 Mode = State.Mode & static_cast<uint8>(~WispOtherWay);
	bool bOtherWay = (State.Mode & WispOtherWay) != 0;
	if (Mode == WispNew)
	{
		Mode = WispGlide;
		bOtherWay = State.Variation < 0.5f;
		State.ModeTime = 1.f + 2.f * FMath::Frac(State.Variation * 7.f);
	}

	// Roettene holder ogsaa ladningen fast.
	if (!View.bRooted) { State.ModeTime -= Dt; }
	if (Mode == WispGlide && State.ModeTime <= 0.f && !View.bRooted)
	{
		if (View.Seen <= WispShotRange && ShotPause <= 0.f)
		{
			Mode = WispCharge;
			State.ModeTime += WispChargeTime;
			ShotPause = WispShotGap;
		}
		else { State.ModeTime = 0.f; }
	}
	else if (Mode == WispCharge && State.ModeTime <= 0.f)
	{
		Mode = WispGlide;
		State.ModeTime += WispShotEvery - WispChargeTime;
		FEnemyShot Shot;
		Shot.Position = View.Position + View.Toward * 30.f;
		Shot.Velocity = View.Toward * OrbSpeed;
		Shot.Radius = OrbRadius;
		Shot.Damage = OrbDamage;
		Shot.Life = OrbLife;
		Shot.Kind = EHordeKind::Lampwisp;
		Shots.Add(Shot);
	}

	// Inn eller ut til den er i beltet, og rundt spilleren hele tiden.
	constexpr float Middle = (WispNear + WispFar) * 0.5f;
	const float Inward = FMath::Clamp((View.Seen - Middle) / ((WispFar - WispNear) * 0.5f), -1.f, 1.f);
	FVector2f Around(-View.Toward.Y, View.Toward.X);
	if (bOtherWay) { Around = Around * -1.f; }
	const FVector2f Free = SlowAtWall(View.Position, Around);
	// Staar veggen i veien, snur den. Etterpaa peker den bort fra veggen, saa den snur ikke tilbake.
	if (Free.X * Around.X + Free.Y * Around.Y < 0.3f)
	{
		bOtherWay = !bOtherWay;
		Around = Around * -1.f;
	}
	// Hver for seg, saa den glir ut av et hjoerne i stedet for aa rygge inn i det.
	const FVector2f InOrOut = SlowAtWall(View.Position, View.Toward * Inward);
	const FVector2f Wanted = InOrOut + SlowAtWall(View.Position, Around) * (1.f - 0.6f * InOrOut.Size());
	const float Pace = View.Speed * (Mode == WispCharge ? 0.35f : 1.f) / FMath::Max(1.f, Wanted.Size());
	State.Drive = Wanted * Pace + FVector2f(BackFromWall(View.Position.X), BackFromWall(View.Position.Y));
	State.Aim = View.Toward;
	State.Mode = static_cast<uint8>(Mode | (bOtherWay ? WispOtherWay : 0));
}
