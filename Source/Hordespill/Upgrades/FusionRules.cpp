#include "FusionRules.h"

#include "../GameText.h"

TConstArrayView<FFusionRecipe> FusionRules::GetRecipes()
{
	static const FFusionRecipe Recipes[] = {
		{ EHordeFusion::Daybreak, TEXT("aurora"), TEXT("first-light"), EHordeUpgrade::Power, GameText::Daybreak, GameText::DaybreakText },
		{ EHordeFusion::WallOfSound, TEXT("lyric"), TEXT("heartbreaker"), EHordeUpgrade::Tempo, GameText::WallOfSound, GameText::WallOfSoundText },
		{ EHordeFusion::WildGarden, TEXT("juniper"), TEXT("last-harvest"), EHordeUpgrade::Reach, GameText::WildGarden, GameText::WildGardenText },
	};
	return Recipes;
}

const FFusionRecipe* FusionRules::Find(FName Character, FName Weapon)
{
	for (const FFusionRecipe& Recipe : GetRecipes())
	{
		if (Character == Recipe.Character && Weapon == Recipe.Weapon) { return &Recipe; }
	}
	return nullptr;
}
