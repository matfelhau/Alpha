#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/NavigationConfig.h"

/**
 * Menyene og runden leser alle tastene selv. Uten dette flytter Tab tastaturet til et annet sted i vinduet: tastene slutter aa virke,
 * og Unreal tegner en blaa ramme rundt spillet.
 */
class FMenyNavigasjon : public FNavigationConfig
{
public:
	FMenyNavigasjon()
	{
		bTabNavigation = false;
		bKeyNavigation = false;
		bAnalogNavigation = false;
	}
};
