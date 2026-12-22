#pragma once

#include "CoreMinimal.h"

struct FPastRun;

/** Karakteren til en runde, lavest foerst. Bare for moro, og gir ingen beloenning. */
enum class ERunRank : uint8 { C, B, A, S };

struct FRunRanks
{
	ERunRank Time = ERunRank::C;
	ERunRank Kills = ERunRank::C;
	ERunRank Hits = ERunRank::C;
	ERunRank Total = ERunRank::C;
};

/** Karakteren og navnet paa en runde. Regnes ut fra det som er lagret, saa gamle runder faar det ogsaa. */
namespace RunRank
{
	// Grensene for B, A og S. Forslag, og kan endres fritt.
	inline constexpr float Seconds[] = { 240.f, 420.f, 600.f };
	inline constexpr float Kills[] = { 600.f, 1500.f, 3000.f };
	/** Treff i minuttet, der lavest er best. */
	inline constexpr float HitsPerMinute[] = { 2.f, 1.f, 0.5f };

	HORDESPILL_API float GetHitsPerMinute(const FPastRun& Run);
	HORDESPILL_API FRunRanks Get(const FPastRun& Run);
	HORDESPILL_API const TCHAR* GetLetter(ERunRank Rank);

	/** Navnet paa kortene spilleren endte med, som Ember Storm, og en setning om dem. */
	HORDESPILL_API FString GetName(const FPastRun& Run);
	HORDESPILL_API FString GetText(const FPastRun& Run);
}
