#pragma once

#include "CoreMinimal.h"

/**
 * De to plassene til hjelperne paa Prepare. Plassene ligger fast: byttes den ene, blir den andre staaende.
 * Kjenner bare navnene, saa reglene for hvem som kan hjelpe, staar i Candidates.
 */
class HORDESPILL_API FHjelpevalg
{
public:
	static constexpr int32 NumSlots = 2;

	/** Laget slik det er naa. Hjelpere som alt har en plass, beholder den. */
	void Sync(const TArray<FName>& Helpers);
	FName Get(int32 Slot) const { return Slot >= 0 && Slot < NumSlots ? Slots[Slot] : FName(); }
	TArray<FName> GetAll() const;

	/** Neste i Candidates som ikke er med. Etter den siste blir plassen tom. */
	void Cycle(int32 Slot, const TArray<FName>& Candidates);
	void Remove(int32 Slot) { if (Slot >= 0 && Slot < NumSlots) { Slots[Slot] = FName(); } }
	/** NewLeader skal spilles. Var hun hjelper, tar den forrige plassen hennes hvis hun kan hjelpe. */
	void Lead(FName NewLeader, FName OldLeader, bool bOldCanHelp);

private:
	FName Slots[NumSlots];
};
