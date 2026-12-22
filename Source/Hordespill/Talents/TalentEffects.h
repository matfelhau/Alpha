#pragma once

#include "CoreMinimal.h"

struct FBurstSettings;
struct FChordSettings;
struct FDropSettings;
struct FHarvestSettings;
struct FOvergrowthSettings;
struct FSlashSettings;
struct FTrailSettings;

/** Hva nivaa 3 og 5 gjoer med hver evne. Tallene er forslag og kan endres fritt her. Tekstene staar i Meny/TalentVisning.cpp. */
namespace TalentEffects
{
	inline constexpr float ArcReach = 1.2f;
	inline constexpr float TrailLife = 2.f;
	/** Sporet flyter mot fiender saa fort, saa langt fra der det ble lagt, og ser saa langt. */
	inline constexpr float TrailSpeed = 110.f;
	inline constexpr float TrailDrift = 160.f;
	inline constexpr float TrailSight = 320.f;
	inline constexpr float BurstPush = 1.6f;
	inline constexpr float BurstDelay = 1.f;

	inline constexpr float ChordReach = 1.2f;
	inline constexpr int32 ChordDoubleEvery = 4;
	/** Hver ring paa full kjede stopper dem saa lenge. Kortere enn et slag (0,55), saa de aldri staar helt stille. */
	inline constexpr float DropStop = 0.3f;
	inline constexpr int32 EncoreMoreRings = 2;
	inline constexpr int32 EncoreUses = 2;

	inline constexpr float ReapWidth = 1.3f;
	inline constexpr int32 ReapAroundEvery = 5;
	inline constexpr int32 OvergrowthMoreFlowers = 5;
	inline constexpr float OvergrowthRooted = 1.25f;
	inline constexpr float HarvestReach = 1.25f;
	inline constexpr int32 HarvestRegrowEvery = 3;

	// Tar tallene evnen har uten talent. Nivaa 1 endrer ingenting.
	HORDESPILL_API void ApplyArc(FSlashSettings& Settings, int32 Level);
	HORDESPILL_API void ApplyReap(FSlashSettings& Settings, int32 Level);
	HORDESPILL_API void ApplyTrail(FTrailSettings& Settings, int32 Level);
	HORDESPILL_API void ApplyBurst(FBurstSettings& Settings, int32 Level);
	HORDESPILL_API void ApplyChord(FChordSettings& Settings, int32 Level);
	HORDESPILL_API void ApplyDrop(FDropSettings& Settings, int32 Level);
	HORDESPILL_API void ApplyEncore(FChordSettings& Settings, int32 Level);
	HORDESPILL_API void ApplyOvergrowth(FOvergrowthSettings& Settings, int32 Level);
	HORDESPILL_API void ApplyHarvest(FHarvestSettings& Settings, int32 Level);
}
