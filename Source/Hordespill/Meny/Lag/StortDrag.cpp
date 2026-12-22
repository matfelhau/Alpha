#include "StortDrag.h"

void FStortDrag::Update(float DeltaSeconds, int32 Gained, int32 ToNext, bool bPulling)
{
	if (bPulling && !bWasPulling) { Reset(); }
	bWasPulling = bPulling;
	Age += DeltaSeconds;
	Idle += DeltaSeconds;
	// Suges alt inn, er det ett drag selv om det kommer i stoet.
	const bool bOver = Idle > (bBig ? HoldSeconds + FadeSeconds : Gap) || (!bBig && Age > MaxGather);
	if (Total > 0 && bOver && !bPulling) { Reset(); }
	if (Gained > 0)
	{
		// Et tall som toner ut, faar ikke mer i seg. Ellers ville vanlig plukking holdt det i live.
		if (bBig && !bPulling && Idle > Gap) { Gained = 0; }
		else
		{
			if (Total == 0)
			{
				Needed = ToNext;
				Age = 0.f;
			}
			Total += Gained;
			Idle = 0.f;
		}
	}
	bBig |= Total > 0 && (bPulling || (Total >= MinShown && Total >= LevelShare * Needed));
	const double Left = Total - Counted;
	Counted = Left < 1.0 ? Total : Counted + Left * (1.0 - FMath::Exp(-7.f * DeltaSeconds));
}

float FStortDrag::GetShown() const
{
	return bBig ? FMath::Clamp((HoldSeconds + FadeSeconds - Idle) / FadeSeconds, 0.f, 1.f) : 0.f;
}

float FStortDrag::GetSize() const
{
	return FMath::Clamp(0.75f + 0.25f * FMath::Log2(FMath::Max(1, Total) / 40.f), 1.f, 1.8f);
}
