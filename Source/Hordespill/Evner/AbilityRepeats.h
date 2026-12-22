#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

/** Teller bruk av en evne, og sier fra hver Every gang. Every 0 er uten kort, og da telles det ikke. */
struct FUseCounter
{
	int32 Used = 0;

	bool Count(int32 Every)
	{
		if (Every <= 0) { return false; }
		Used = (Used + 1) % Every;
		return Used == 0;
	}
};

/** Evner som gaar av en gang til, litt etter den foerste og paa samme sted. Entry er det som trengs for aa bruke den. Ren C++. */
template <typename EntryType>
class TAbilityRepeats
{
public:
	void Reset() { Waiting.Reset(); }
	void Add(const EntryType& Entry, float Delay) { Waiting.Add({ Entry, Delay }); }
	int32 Num() const { return Waiting.Num(); }

	/** Kaller Use for dem som er klare, i rekkefoelgen de ble lagt til. */
	void Step(float DeltaSeconds, TFunctionRef<void(const EntryType&)> Use)
	{
		for (int32 Index = 0; Index < Waiting.Num();)
		{
			Waiting[Index].Left -= DeltaSeconds;
			if (Waiting[Index].Left > 0.f) { ++Index; continue; }
			const EntryType Ready = Waiting[Index].Entry;
			Waiting.RemoveAt(Index);
			Use(Ready);
		}
	}

private:
	struct FWaiting
	{
		EntryType Entry;
		float Left = 0.f;
	};
	TArray<FWaiting> Waiting;
};
