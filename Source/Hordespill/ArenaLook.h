#pragma once

#include "CoreMinimal.h"

/** Delene som kan staa utenfor muren. Rekkefoelgen er den samme som i FArenaLook::Weights. */
enum class EArenaPart : uint8
{
	Pillar, FallenPillar, Stone, Tree, Bush, Rock, Count
};

/** Alt som skiller ett kart fra et annet. Nye kart lages ved aa legge til en rad i ArenaLook.cpp. */
struct FArenaLook
{
	const TCHAR* Name;

	// Gulv
	FColor Tile, TileAlt, Joint, Inlay, Outside;
	/** Lyshetsvariasjon mellom heller, og andel heller som er borte. */
	float TileVariation, MissingTiles;
	FColor Patch;
	int32 Patches;
	FColor Grass;
	int32 GrassTufts;

	// Sprekker i gulvet. Glow holdes lavt, saa ildkulene alltid lyser sterkest.
	int32 Cracks;
	FColor CrackCore, CrackRim;
	float CrackGlow;

	// Mur og pynt
	FColor Wall, WallCap, Stone, Trim, Leaf, LeafDark, Trunk;
	float WallMissing;
	FColor Lantern, LanternCore;
	float LanternGlow;
	/** Hvor ofte hver del velges utenfor muren. */
	float Weights[static_cast<int32>(EArenaPart::Count)];
	/** Rund port i stedet for en knust firkantet. */
	bool bRoundGate;

	// Lys: PP_Toon ganger flatefargen med disse. Figurer og fiender faar samme tone, saa de holdes milde.
	FRotator Sun;
	FLinearColor LightTint, MidTint, ShadowTint;
	FColor Background;
};

namespace Hordespill
{
	TConstArrayView<FArenaLook> GetArenaLooks();
}
