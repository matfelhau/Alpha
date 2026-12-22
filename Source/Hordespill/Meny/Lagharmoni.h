#pragma once

#include "CoreMinimal.h"

enum class EHordeElement : uint8;

/** En paa laget, slik reglene trenger det. */
struct FLagmedlem
{
	FName Id;
	EHordeElement Element = {};
	TArray<FName> Abilities;
	/** Hjelpere bruker bare denne. Tom hos den man spiller. */
	FName Assist;
};

/** To paa laget som gjoer hverandre sterkere. */
struct FLagbaand
{
	int32 First = 0;
	int32 Second = 0;
	FString Title;
	FString Text;
};

/** Bare det som faktisk skjer i runden: reaksjonene i ReactionRules, og evner som lever av effekten de andre legger paa. */
namespace Lagharmoni
{
	/** Hoeyst ett baand mellom to. Leader er den man spiller, og staar foerst. */
	HORDESPILL_API TArray<FLagbaand> Find(const TArray<FLagmedlem>& Team);
}
