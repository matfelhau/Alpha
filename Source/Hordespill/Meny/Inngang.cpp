#include "Inngang.h"

bool FInngang::Tick(float RealSeconds)
{
	Time += RealSeconds;
	if (bTravelling || IsShowing()) { return false; }
	// Et bilde som hakker, skal ikke korte ned reisen.
	if (Time > InngangRegler::Show) { Time = InngangRegler::Show; }
	bTravelling = true;
	return true;
}

void FInngang::Skip()
{
	if (!IsShowing() || Time < InngangRegler::NoSkip) { return; }
	Time = InngangRegler::Show;
}

float FInngang::GetShown() const
{
	if (IsShowing()) { return FMath::Clamp(Time / InngangRegler::FadeIn, 0.f, 1.f); }
	return FMath::Clamp(1.f - (Time - InngangRegler::Show) / InngangRegler::FadeOut, 0.f, 1.f);
}
