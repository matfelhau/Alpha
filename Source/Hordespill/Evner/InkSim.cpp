#include "InkSim.h"

#include "../HordeSim.h"

bool FLongStrokeSim::TickTrigger(float DeltaSeconds, bool bHasTarget, float AttackSpeed)
{
	Cooldown -= FMath::Max(0.f, DeltaSeconds);
	if (Cooldown > 0.f) { return false; }
	if (!bHasTarget)
	{
		Cooldown = 0.f;
		return false;
	}
	// Tar med resten, saa takten er lik ved alle bildefrekvenser.
	Cooldown = FMath::Max(Cooldown + Settings.Interval / FMath::Max(AttackSpeed, 0.01f), 0.f);
	return true;
}

void FLongStrokeSim::Paint(const FVector2f& Start, const FVector2f& Direction, float Area, float Strength)
{
	FStroke& Stroke = Strokes.AddDefaulted_GetRef();
	Stroke.Start = Start;
	Stroke.Along = Direction * (Settings.Length * Area);
	Stroke.Radius = Settings.Radius * Area;
	Stroke.Strength = Strength;
	Stroke.Struck.Init(false, FHordeSim::MaxSlots);
}

void FLongStrokeSim::Step(float DeltaSeconds, TFunctionRef<void(FStroke& Stroke, const FVector2f& Painted)> Strike)
{
	if (!(DeltaSeconds > 0.f)) { return; }
	for (int32 Index = Strokes.Num() - 1; Index >= 0; --Index)
	{
		FStroke& Stroke = Strokes[Index];
		const bool bPainting = Stroke.Age < Settings.Time;
		Stroke.Age += DeltaSeconds;
		// Bare mens hun maler. Den som gaar inn i blekket etterpaa, blir ikke truffet.
		if (bPainting) { Strike(Stroke, Stroke.Along * GetShare(Stroke)); }
		if (Stroke.Age >= Settings.Time + Settings.FadeTime) { Strokes.RemoveAt(Index, EAllowShrinking::No); }
	}
}

bool FSecondDraftSim::Step(float DeltaSeconds)
{
	if (!IsActive()) { return false; }
	Age += FMath::Max(0.f, DeltaSeconds);
	if (Age < Settings.Time) { return false; }
	Age = -1.f;
	return true;
}
