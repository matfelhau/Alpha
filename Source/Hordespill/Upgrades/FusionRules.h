#pragma once

#include "CoreMinimal.h"
#include "UpgradeSim.h"

/** En powerup paa topp og signaturvaapenet til figuren smelter sammen til en av disse. Hver figur har to aa velge mellom, og tar en av dem i runden. */
enum class EHordeFusion : uint8
{
	None,
	/** Aurora: hvert sveip sender en boelge hele veien rundt. */
	Daybreak,
	/** Lyric: hver lydring faar to ekko. */
	WallOfSound,
	/** Juniper: Reap gaar alltid hele veien rundt, og naar lenger. */
	WildGarden,
	/** Aurora: hvert sveip sender en boelge rett fram, dobbelt saa sterk. */
	Noon,
	/** Lyric: hver tredje ring treffer mye hardere. */
	Solo,
	/** Juniper: hvert tredje Reap treffer mye hardere. */
	HarvestMoon,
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
	/** Den andre det kan velges mellom, eller null. */
	const FFusionRecipe* Other = nullptr;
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

	/** Noon, regnet i skaden til en vanlig boelge. Den gaar bare framover, og Daybreak hele veien rundt. */
	inline constexpr float NoonDamage = 2.f;
	/** Solo og Harvest Moon: hvert saa mange angrep, og hvor mye hardere. */
	inline constexpr int32 HeavyEvery = 3;
	inline constexpr float HeavyDamage = 3.f;

	HORDESPILL_API TConstArrayView<FFusionRecipe> GetRecipes();
	/** De figuren kan velge mellom med dette vaapenet. Begge trenger det samme kortet paa topp. */
	HORDESPILL_API TArray<const FFusionRecipe*> Find(FName Character, FName Weapon);
}
