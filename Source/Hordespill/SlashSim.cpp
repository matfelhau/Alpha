#include "SlashSim.h"

#include "HordeRoster.h"
#include "HordeSim.h"
#include "Upgrades/UpgradeSim.h"
#include "Weapons/WeaponSim.h"

FSlashSettings SlashNumbers::GetArc(EHordeElement Element)
{
	FSlashSettings Arc;
	if (Element == EHordeElement::Sound)
	{
		Arc.Damage = 4.f;
		Arc.Interval = 0.32f;
		Arc.Radius = 320.f;
		Arc.Knockback = 400.f;
	}
	return Arc;
}

FSlashSettings SlashNumbers::GetReap()
{
	FSlashSettings Reap;
	Reap.Damage = 12.f;
	Reap.Knockback = 260.f;
	Reap.Radius = 330.f;
	Reap.Arc = 200.f;
	Reap.Interval = 0.65f;
	Reap.Steps = { { 10.f / 30.f, -1.f } };
	Reap.FullTime = 0.6f;
	Reap.Lead = 0.1f;
	Reap.HeavyEvery = 0;
	return Reap;
}

FSlashSettings SlashNumbers::GetKick()
{
	FSlashSettings Kick;
	Kick.Damage = 9.f;
	Kick.Knockback = 300.f;
	Kick.Radius = 300.f;
	Kick.Arc = 120.f;
	Kick.Interval = 0.6f;
	// Bilde 11 i klippet. Foten gaar fra hennes hoeyre mot venstre.
	Kick.Steps = { { 10.f / 30.f, -1.f } };
	Kick.FullTime = 0.6f;
	Kick.HeavyEvery = 0;
	return Kick;
}

FSlashSettings SlashNumbers::WithFactors(FSlashSettings Settings, const FUpgradeFactors& Factors)
{
	Settings.Damage *= Factors.Damage;
	Settings.Interval /= FMath::Max(Factors.AttackSpeed, 0.01f);
	Settings.Radius *= Factors.Area;
	return Settings;
}

void FSlashSim::Reset()
{
	Struck.Init(false, FHordeSim::MaxSlots);
	Cooldown = 0.f;
	Age = 1000.f;
	Count = 0;
	bHeavy = false;
	bStriking = false;
}

bool FSlashSim::TickTrigger(float DeltaSeconds, bool bHasTarget, const FVector2f& Direction, const FSlashSettings& Settings)
{
	Cooldown -= FMath::Max(0.f, DeltaSeconds);
	if (Cooldown > 0.f) { return false; }
	if (!bHasTarget)
	{
		// Klar, men sparer ikke opp flere sveip.
		Cooldown = 0.f;
		return false;
	}
	// Tar med resten, saa takten er lik ved alle bildefrekvenser. Etter et langt hakk kommer bare ett sveip.
	Cooldown = FMath::Max(Cooldown + Settings.Interval, 0.f);
	++Count;
	bHeavy = Settings.HeavyEvery > 0 && Count % Settings.HeavyEvery == 0;
	Step = (Count - 1) % Settings.Steps.Num();
	Side = Settings.Steps[Step].Side;
	HitTime = Settings.Steps[Step].HitTime;
	Rate = FMath::Max(1.f, Settings.FullTime / FMath::Max(Settings.Interval, 0.01f));
	Swing = Settings;
	if (bHeavy)
	{
		Swing.Damage *= Settings.HeavyDamage;
		Swing.Knockback *= Settings.HeavyKnockback;
		Swing.Radius *= Settings.HeavyRadius;
		Swing.Arc = FMath::Min(Swing.Arc * Settings.HeavyArc, 360.f);
	}
	Age = 0.f;
	Facing = FMath::Atan2(Direction.Y, Direction.X);
	Struck.Init(false, FHordeSim::MaxSlots);
	bStriking = true;
	return true;
}

void FSlashSim::Strengthen(const FWeaponAttack& Attack)
{
	Swing.Radius *= Attack.Area;
	Swing.Damage *= Attack.Damage;
	if (Attack.bFullCircle) { Swing.Arc = 360.f; }
}

bool FSlashSim::Advance(float DeltaSeconds)
{
	Age = FMath::Min(Age + FMath::Max(0.f, DeltaSeconds) * Rate, 1000.f);
	if (!bStriking || Age < HitTime) { return false; }
	bStriking = false;
	return true;
}

bool FSlashSim::IsInArc(const FVector2f& Offset, float EnemyRadius) const
{
	return SlashNumbers::IsInArc(Offset, EnemyRadius, Facing, GetArc());
}

bool SlashNumbers::IsInArc(const FVector2f& Offset, float EnemyRadius, float Facing, float Arc)
{
	const float Distance = Offset.Size();
	if (Distance <= EnemyRadius) { return true; }
	const float HalfWidth = FMath::Asin(FMath::Min(1.f, EnemyRadius / Distance));
	return FMath::Abs(FMath::FindDeltaAngleRadians(Facing, FMath::Atan2(Offset.Y, Offset.X))) - HalfWidth <= Arc * 0.5f;
}
