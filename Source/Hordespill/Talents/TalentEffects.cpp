#include "TalentEffects.h"

#include "../AbilitySim.h"
#include "../ChordSim.h"
#include "../Evner/DropSim.h"
#include "../Evner/GardenSim.h"
#include "../SlashSim.h"
#include "TalentSim.h"

void TalentEffects::ApplyArc(FSlashSettings& Settings, int32 Level)
{
	Settings.Damage *= TalentRules::GetDamage(Level);
	if (Level >= 3) { Settings.Radius *= ArcReach; }
	if (Level >= 5) { Settings.HeavyArc = 360.f / Settings.Arc; }
}

void TalentEffects::ApplyReap(FSlashSettings& Settings, int32 Level)
{
	Settings.Damage *= TalentRules::GetDamage(Level);
	if (Level >= 3) { Settings.Arc *= ReapWidth; }
	if (Level < 5) { return; }
	// Bare bredere, ikke kraftigere.
	Settings.HeavyEvery = ReapAroundEvery;
	Settings.HeavyDamage = 1.f;
	Settings.HeavyKnockback = 1.f;
	Settings.HeavyRadius = 1.f;
	Settings.HeavyArc = 360.f / Settings.Arc;
}

void TalentEffects::ApplyTrail(FTrailSettings& Settings, int32 Level)
{
	Settings.Damage *= TalentRules::GetDamage(Level);
	if (Level >= 3) { Settings.Life *= TrailLife; }
	if (Level < 5) { return; }
	Settings.FollowSpeed = TrailSpeed;
	Settings.FollowDrift = TrailDrift;
	Settings.FollowSight = TrailSight;
}

void TalentEffects::ApplyBurst(FBurstSettings& Settings, int32 Level)
{
	Settings.Damage *= TalentRules::GetDamage(Level);
	Settings.Bonus *= TalentRules::GetDamage(Level);
	if (Level >= 3) { Settings.Knockback *= BurstPush; }
	if (Level >= 5) { Settings.RepeatDelay = BurstDelay; }
}

void TalentEffects::ApplyChord(FChordSettings& Settings, int32 Level)
{
	Settings.Damage *= TalentRules::GetDamage(Level);
	if (Level >= 3) { Settings.MaxRadius *= ChordReach; }
	if (Level >= 5) { Settings.DoubleEvery = ChordDoubleEvery; }
}

void TalentEffects::ApplyDrop(FDropSettings& Settings, int32 Level)
{
	Settings.ChainDamage *= TalentRules::GetDamage(Level);
	if (Level >= 3) { Settings.bForgive = true; }
	if (Level >= 5) { Settings.FullStop = DropStop; }
}

void TalentEffects::ApplyEncore(FChordSettings& Settings, int32 Level)
{
	Settings.EncorePower *= TalentRules::GetDamage(Level);
	if (Level >= 3) { Settings.EncoreRings += EncoreMoreRings; }
	if (Level >= 5) { Settings.EncoreUses = EncoreUses; }
}

void TalentEffects::ApplyOvergrowth(FOvergrowthSettings& Settings, int32 Level)
{
	Settings.Damage *= TalentRules::GetDamage(Level);
	if (Level >= 3) { Settings.Flowers += OvergrowthMoreFlowers; }
	if (Level >= 5) { Settings.RootedDamage = OvergrowthRooted; }
}

void TalentEffects::ApplyHarvest(FHarvestSettings& Settings, int32 Level)
{
	Settings.Damage *= TalentRules::GetDamage(Level);
	if (Level >= 3) { Settings.Radius *= HarvestReach; }
	if (Level >= 5) { Settings.RegrowEvery = HarvestRegrowEvery; }
}
