#include "RundeLagLagring.h"

#include "../../GameText.h"

URundeLagLagring& URundeLagLagring::Get()
{
	return *GetMutableDefault<URundeLagLagring>();
}

const TCHAR* URundeLagLagring::GetName(ERundedel Part)
{
	switch (Part)
	{
	case ERundedel::KillStreak: return GameText::KillStreak;
	case ERundedel::Countdown: return GameText::Countdown;
	case ERundedel::PickupFeed: return GameText::PickupFeed;
	case ERundedel::Minimap: return GameText::Minimap;
	case ERundedel::Callouts: return GameText::Callouts;
	case ERundedel::Rings: return GameText::Rings;
	case ERundedel::QuietHud: return GameText::QuietHud;
	case ERundedel::Reactions: return GameText::Reactions;
	case ERundedel::BigPull: return GameText::BigPull;
	case ERundedel::NearMiss: return GameText::NearMiss;
	default: return TEXT("");
	}
}

bool URundeLagLagring::IsOn(ERundedel Part) const
{
	switch (Part)
	{
	case ERundedel::KillStreak: return bKillStreak;
	case ERundedel::Countdown: return bCountdown;
	case ERundedel::PickupFeed: return bPickupFeed;
	case ERundedel::Minimap: return bMinimap;
	case ERundedel::Callouts: return bCallouts;
	case ERundedel::Rings: return bRings;
	case ERundedel::QuietHud: return bQuietHud;
	case ERundedel::Reactions: return bReactions;
	case ERundedel::BigPull: return bBigPull;
	case ERundedel::NearMiss: return bNearMiss;
	default: return false;
	}
}

void URundeLagLagring::Set(ERundedel Part, bool bOn)
{
	switch (Part)
	{
	case ERundedel::KillStreak: bKillStreak = bOn; break;
	case ERundedel::Countdown: bCountdown = bOn; break;
	case ERundedel::PickupFeed: bPickupFeed = bOn; break;
	case ERundedel::Minimap: bMinimap = bOn; break;
	case ERundedel::Callouts: bCallouts = bOn; break;
	case ERundedel::Rings: bRings = bOn; break;
	case ERundedel::QuietHud: bQuietHud = bOn; break;
	case ERundedel::Reactions: bReactions = bOn; break;
	case ERundedel::BigPull: bBigPull = bOn; break;
	case ERundedel::NearMiss: bNearMiss = bOn; break;
	default: break;
	}
}
