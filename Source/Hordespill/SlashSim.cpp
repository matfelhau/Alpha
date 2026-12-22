#include "SlashSim.h"

#include "HordeRoster.h"
#include "HordeSim.h"

FSlashSettings SlashNumbers::GetSword(EHordeElement Element)
{
	FSlashSettings Sword;
	if (Element == EHordeElement::Sound)
	{
		Sword.Damage = 4.f;
		Sword.Interval = 0.32f;
		Sword.Radius = 290.f;
		Sword.Knockback = 260.f;
	}
	return Sword;
}

FSlashSettings SlashNumbers::GetReap()
{
	FSlashSettings Reap;
	Reap.Damage = 12.f;
	Reap.Knockback = 260.f;
	Reap.Radius = 330.f;
	Reap.Arc = 200.f;
	Reap.Interval = 0.8f;
	Reap.SwingTime = 0.2f;
	Reap.bAlternate = false;
	Reap.HeavyEvery = 0;
	return Reap;
}

void FSlashSim::Reset()
{
	Struck.Init(false, FHordeSim::MaxSlots);
	Cooldown = 0.f;
	Age = 1000.f;
	Side = 1.f;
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
	Side = Settings.bAlternate && Count % 2 == 0 ? -1.f : 1.f;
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

bool FSlashSim::Advance(float DeltaSeconds)
{
	Age = FMath::Min(Age + FMath::Max(0.f, DeltaSeconds), 1000.f);
	const bool bCanHit = bStriking;
	// Slaar ogsaa i bildet der sveipet blir ferdig.
	if (Age >= Swing.SwingTime) { bStriking = false; }
	return bCanHit;
}

bool FSlashSim::HasPassed(const FVector2f& Offset, float EnemyRadius) const
{
	const float Distance = Offset.Size();
	if (Distance <= EnemyRadius) { return true; }
	const float HalfWidth = FMath::Asin(FMath::Min(1.f, EnemyRadius / Distance));
	// Vinkel fra starten av buen i svingretningen, 0..2pi.
	float Along = FMath::Fmod(Side * (FMath::Atan2(Offset.Y, Offset.X) - GetAngle(0.f)), UE_TWO_PI);
	if (Along < 0.f) { Along += UE_TWO_PI; }
	return Along - HalfWidth <= GetArc() * GetProgress() || Along + HalfWidth >= UE_TWO_PI;
}
