#include "RundeRo.h"

void FRundeHeling::Update(float Health, float MaxHealth, float DeltaSeconds)
{
	if (Last < 0.f)
	{
		Last = Settled = Health;
		return;
	}
	Age += DeltaSeconds;
	if (Health > Last)
	{
		if (Age >= Life) { Amount = 0.f; }
		Amount += Health - Last;
		Age = 0.f;
	}
	Last = Health;
	if (Age >= Hold) { Settled += DeltaSeconds * MaxHealth / FillSeconds; }
	// Et treff tar av den groenne delen foerst.
	Settled = FMath::Min(Settled, Health);
}

float FRundeHeling::GetShown() const
{
	return GetAmount() > 0 ? FMath::Clamp((Life - Age) / 0.4f, 0.f, 1.f) : 0.f;
}

void FRundeRo::Update(bool bFight, bool bWanted, float DeltaSeconds)
{
	Calm = bFight || !bWanted ? 0.f : Calm + DeltaSeconds;
	const float Step = Calm < Wait ? DeltaSeconds / InSeconds : -DeltaSeconds / OutSeconds;
	Shown = FMath::Clamp(Shown + Step, 0.f, 1.f);
}

float RundeExp::GetNear(float Fraction)
{
	return FMath::Clamp((Fraction - NearFrom) / (1.f - NearFrom), 0.f, 1.f);
}
