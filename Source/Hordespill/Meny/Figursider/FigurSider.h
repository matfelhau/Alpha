#pragma once

#include "CoreMinimal.h"

class AMenyActor;
class FVaapensyn;
struct FSidefigur;

/** Sidene rundt figurene, slik de er meldt inn i menyen. Aapnes med AMenyActor::OpenPage. */
namespace FigurSider
{
	inline const FName Prepare(TEXT("prepare"));
	inline const FName Poses(TEXT("poses"));
	inline const FName Abilities(TEXT("abilities"));
	inline const FName Story(TEXT("story"));
	inline const FName Bond(TEXT("bond"));
	inline const FName Element(TEXT("element"));
	inline const FName Weapons(TEXT("weapons"));
	inline const FName Collection(TEXT("collection"));

	inline const FName Showcase(TEXT("showcase"));
	inline const FName PlayStyle(TEXT("playstyle"));
	inline const FName Inspect(TEXT("inspect"));

	/** Hele figuren mellom overskriften og navnet paa Prepare. */
	inline const FVector PrepareShot(787.0, 0.0, 73.0);

	/** Figuren siden handler om: den man har bladd fram paa Characters, ellers den som er valgt. */
	FSidefigur GetShown(const AMenyActor& Menu);
	/** Inspect Weapon naar den er oppe, ellers null. */
	TSharedPtr<FVaapensyn> GetInspection();
	/** Hjelperen paa plassen, naar modellen hennes finnes. */
	FName GetHelper(const AMenyActor& Menu, int32 Slot);
}
