#pragma once

#include "CoreMinimal.h"

enum class EHordeElement : uint8;

/** Awakeningene som virker i denne runden. Uten noen er alt som vanlig. */
struct FHordeAwakening
{
	/** Fire: en fiende som doer mens den brenner, tenner den naermeste. */
	bool bKindredFlame = false;
	/** Sound: sjokkboelgen kommer paa det fjerde treffet. */
	bool bFourthBeat = false;
	/** Bloom: en fiende som doer mens den holdes fast, sprekker. */
	bool bBurstBloom = false;
};

/** En Awakening slik siden viser den. */
struct FAwakeningRow
{
	EHordeElement Element;
	const TCHAR* Name;
	const TCHAR* Text;
	bool FHordeAwakening::* Turns;
};

/** Alt om Awakening staar her. Antall runder og tallene for virkningene er forslag. */
namespace AwakeningRules
{
	/** Fullfoerte runder med elementet. */
	inline constexpr int32 RunsNeeded = 10;

	/** Hvor langt flammen hopper. */
	inline constexpr float FlameRange = 420.f;
	/** Flest hopp i ett steg, saa en stor boelge av doede ikke gir et soek for hver. */
	inline constexpr int32 MaxFlames = 24;

	inline constexpr int32 BeatCharges = 4;

	inline constexpr float BurstRadius = 220.f;
	inline constexpr float BurstDamage = 8.f;
	inline constexpr float BurstKnockback = 350.f;
	/** Hver fiende tar skade fra hoeyst en i dette tidsrommet, saa en tett hage ikke toemmer kartet paa en gang. */
	inline constexpr float BurstGuard = 0.25f;

	/** Tom for figurer som ikke har noen ennaa. Hoeyst tre. */
	HORDESPILL_API TConstArrayView<FAwakeningRow> GetRows(FName Figure);
	inline bool IsAwake(int32 Completed) { return Completed >= RunsNeeded; }
	/** Completed gir antall fullfoerte runder med et element. */
	HORDESPILL_API FHordeAwakening Get(FName Figure, TFunctionRef<int32(EHordeElement)> Completed);
}
