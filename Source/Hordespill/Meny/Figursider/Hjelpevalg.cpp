#include "Hjelpevalg.h"

void FHjelpevalg::Sync(const TArray<FName>& Helpers)
{
	for (FName& Slot : Slots)
	{
		if (!Helpers.Contains(Slot)) { Slot = FName(); }
	}
	for (const FName& Helper : Helpers)
	{
		if (Helper.IsNone() || GetAll().Contains(Helper)) { continue; }
		for (FName& Slot : Slots)
		{
			if (Slot.IsNone()) { Slot = Helper; break; }
		}
	}
}

TArray<FName> FHjelpevalg::GetAll() const
{
	TArray<FName> All;
	for (const FName& Slot : Slots)
	{
		if (!Slot.IsNone()) { All.Add(Slot); }
	}
	return All;
}

void FHjelpevalg::Cycle(int32 Slot, const TArray<FName>& Candidates)
{
	if (Slot < 0 || Slot >= NumSlots) { return; }
	const FName Other = Slots[1 - Slot];
	// En tom plass begynner paa den foerste.
	int32 Next = Candidates.Find(Slots[Slot]) + 1;
	while (Candidates.IsValidIndex(Next) && Candidates[Next] == Other) { ++Next; }
	Slots[Slot] = Candidates.IsValidIndex(Next) ? Candidates[Next] : FName();
}

void FHjelpevalg::Lead(FName NewLeader, FName OldLeader, bool bOldCanHelp)
{
	for (FName& Slot : Slots)
	{
		if (Slot == NewLeader) { Slot = bOldCanHelp && OldLeader != NewLeader ? OldLeader : FName(); }
	}
}
