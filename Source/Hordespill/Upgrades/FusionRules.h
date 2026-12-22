#pragma once

#include "CoreMinimal.h"
#include "UpgradeSim.h"

/** En powerup paa topp og signaturvaapenet til figuren smelter sammen til en av disse. Ett Fusion-kort per runde. */
enum class EHordeFusion : uint8
{
	None,
	/** Aurora: hvert sveip sender en boelge hele veien rundt. */
	Daybreak,
	/** Lyric: hver lydring faar to ekko. */
	WallOfSound,
	/** Juniper: Reap gaar alltid hele veien rundt, og naar lenger. */
	WildGarden,
};

struct FFusionRecipe
{
	EHordeFusion Fusion = EHordeFusion::None;
	const TCHAR* Character = nullptr;
	const TCHAR* Weapon = nullptr;
	/** Dette kortet maa vaere paa topp. */
	EHordeUpgrade Needs = EHordeUpgrade::Count;
	const TCHAR* Name = nullptr;
	const TCHAR* Text = nullptr;
};

/** Veien til Fusion i denne runden. */
struct FFusionPath
{
	/** Null naar figuren og vaapenet ikke har noen. */
	const FFusionRecipe* Recipe = nullptr;
	/** Nivaaet paa kortet oppskriften trenger. */
	int32 Level = 0;
	bool bFused = false;
	int32 GetMissing() const { return FMath::Max(0, UpgradeRules::MaxLevel - Level); }
	/** Lyser naar det er ett nivaa igjen, og naar den er klar. */
	bool IsClose() const { return Recipe && !bFused && GetMissing() <= 1; }
};

namespace FusionRules
{
	/** Saa mye mer naar Wild Garden, regnet i rekkevidden til Reap. */
	inline constexpr float GardenArea = 1.4f;
	inline constexpr int32 Echoes = 2;
	/** Sekunder mellom ringen og ekkoene. */
	inline constexpr float EchoDelay = 0.13f;
	/** Andel av skaden i ringen ekkoet kommer fra. */
	inline constexpr float EchoDamage = 0.5f;

	HORDESPILL_API TConstArrayView<FFusionRecipe> GetRecipes();
	/** Null naar figuren ikke har en Fusion med dette vaapenet. */
	HORDESPILL_API const FFusionRecipe* Find(FName Character, FName Weapon);
}
