#include "FusionRules.h"

#include "../GameText.h"

TConstArrayView<FFusionRecipe> FusionRules::GetRecipes()
{
	static const FFusionRecipe Recipes[] = {
		{ EHordeFusion::Daybreak, TEXT("aurora"), TEXT("first-light"), EHordeUpgrade::Power, GameText::Daybreak, GameText::DaybreakText },
		{ EHordeFusion::WallOfSound, TEXT("lyric"), TEXT("heartbreaker"), EHordeUpgrade::Tempo, GameText::WallOfSound, GameText::WallOfSoundText },
		{ EHordeFusion::WildGarden, TEXT("juniper"), TEXT("last-harvest"), EHordeUpgrade::Reach, GameText::WildGarden, GameText::WildGardenText },
		{ EHordeFusion::Noon, TEXT("aurora"), TEXT("first-light"), EHordeUpgrade::Power, GameText::Noon, GameText::NoonText },
		{ EHordeFusion::Solo, TEXT("lyric"), TEXT("heartbreaker"), EHordeUpgrade::Tempo, GameText::Solo, GameText::SoloText },
		{ EHordeFusion::HarvestMoon, TEXT("juniper"), TEXT("last-harvest"), EHordeUpgrade::Reach, GameText::HarvestMoon, GameText::HarvestMoonText },
	};
	return Recipes;
}

TArray<const FFusionRecipe*> FusionRules::Find(FName Character, FName Weapon)
{
	TArray<const FFusionRecipe*> Found;
	for (const FFusionRecipe& Recipe : GetRecipes())
	{
		if (Character == Recipe.Character && Weapon == Recipe.Weapon) { Found.Add(&Recipe); }
	}
	return Found;
}
