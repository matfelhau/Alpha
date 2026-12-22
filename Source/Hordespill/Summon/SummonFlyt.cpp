#include "SummonFlyt.h"

void FSummonFlyt::ShowBanner(ESummonBanner NewBanner)
{
	if (!IsRevealing() && Panel == ESummonPanel::None) { Banner = NewBanner; }
}

void FSummonFlyt::Mark(int32 Index)
{
	if (Index == 0 || Index == 1) { Marked = Index; }
}

void FSummonFlyt::Toggle(ESummonPanel NewPanel)
{
	if (!IsRevealing()) { Panel = Panel == NewPanel ? ESummonPanel::None : NewPanel; }
}

void FSummonFlyt::Start(const TArray<FSummonResult>& NewResults)
{
	Results = NewResults;
	Panel = ESummonPanel::None;
	GateTime = 0.f;
	Shown = 0;
	Heard = 0;
	Wait = 0.f;
	bStopped = false;
}

void FSummonFlyt::Tick(float DeltaSeconds)
{
	if (!IsRevealing()) { return; }
	if (IsAtGate())
	{
		GateTime += DeltaSeconds;
		return;
	}
	if (bStopped || Shown >= Results.Num()) { return; }
	Wait -= DeltaSeconds;
	if (Wait <= 0.f) { ShowOne(); }
}

void FSummonFlyt::ShowOne()
{
	const int32 Stars = Results[Shown].Stars;
	++Shown;
	bStopped = Stars == 5;
	Wait = Stars == 4 ? 0.6f : 0.22f;
}

int32 FSummonFlyt::GetGateStars() const
{
	int32 Best = 3;
	for (const FSummonResult& Result : Results) { Best = FMath::Max(Best, Result.Stars); }
	return FMath::Min(Best, GetGate() < 0.35f ? 3 : GetGate() < 0.65f ? 4 : 5);
}

int32 FSummonFlyt::GetFocus() const
{
	int32 Focus = INDEX_NONE;
	for (int32 Index = 0; Index < Shown; ++Index)
	{
		if (Focus == INDEX_NONE || Results[Index].Stars >= Results[Focus].Stars) { Focus = Index; }
	}
	return Focus;
}

int32 FSummonFlyt::TakeNewStars()
{
	int32 Best = 0;
	for (; Heard < Shown && Results.IsValidIndex(Heard); ++Heard) { Best = FMath::Max(Best, Results[Heard].Stars); }
	return Best;
}

void FSummonFlyt::SkipGate()
{
	if (IsAtGate()) { GateTime = GateSeconds; }
}

void FSummonFlyt::Next()
{
	if (!IsRevealing() || IsAtGate()) { return; }
	if (Shown >= Results.Num()) { Results.Reset(); return; }
	do { ShowOne(); }
	while (!bStopped && Shown < Results.Num());
}

void FSummonFlyt::Skip()
{
	if (!IsRevealing()) { return; }
	if (!IsAtGate() && Shown >= Results.Num()) { Results.Reset(); return; }
	SkipGate();
	Shown = Results.Num();
}
