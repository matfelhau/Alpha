#include "NightSim.h"

#include "../HordeSim.h"
#include "../SlashSim.h"

bool FNightfallSim::TickTrigger(float DeltaSeconds, bool bHasTarget, float AttackSpeed)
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

void FNightfallSim::Launch(const FVector2f& Center, const FVector2f& Direction, float Area, float Strength)
{
	FFan& Fan = Fans.AddDefaulted_GetRef();
	Fan.Center = Center;
	Fan.Facing = FMath::Atan2(Direction.Y, Direction.X);
	Fan.Arc = FMath::DegreesToRadians(Settings.Arc);
	Fan.Radius = Settings.Radius * Area;
	Fan.Strength = Strength;
	Fan.Struck.Init(false, FHordeSim::MaxSlots);
}

void FNightfallSim::LaunchHelper(const FVector2f& Center, float Area)
{
	Launch(Center, FVector2f(1.f, 0.f), Area);
	Fans.Last().Arc = UE_TWO_PI;
	Fans.Last().bHelper = true;
}

void FNightfallSim::Step(float DeltaSeconds, TFunctionRef<void(FFan& Fan, float Reach)> Strike)
{
	if (!(DeltaSeconds > 0.f)) { return; }
	for (int32 Index = Fans.Num() - 1; Index >= 0; --Index)
	{
		FFan& Fan = Fans[Index];
		Fan.Age += DeltaSeconds;
		Strike(Fan, Fan.Radius * FMath::Min(1.f, Fan.Age / Settings.Time));
		if (Fan.Age >= Settings.Time) { Fans.RemoveAt(Index, EAllowShrinking::No); }
	}
}

bool FNightfallSim::IsInFan(const FFan& Fan, const FVector2f& Offset, float EnemyRadius)
{
	return Fan.Arc >= UE_TWO_PI || SlashNumbers::IsInArc(Offset, EnemyRadius, Fan.Facing, Fan.Arc);
}

void FBorrowSim::Reset()
{
	Saved.Reset();
	Total = 0.f;
	Left = 0.f;
}

void FBorrowSim::Save(int32 Slot, float Damage)
{
	if (Saved.Num() == 0) { Saved.Init(0.f, FHordeSim::MaxSlots); }
	if (!Saved.IsValidIndex(Slot)) { return; }
	Saved[Slot] += Damage * Settings.Factor;
	Total += Damage * Settings.Factor;
}

void FBorrowSim::Forget(const TBitArray<>& Alive)
{
	if (Total <= 0.f) { return; }
	Total = 0.f;
	for (int32 Slot = 0; Slot < Saved.Num(); ++Slot)
	{
		if (Saved[Slot] <= 0.f) { continue; }
		if (Alive[Slot]) { Total += Saved[Slot]; }
		else { Saved[Slot] = 0.f; }
	}
}

TArray<float> FBorrowSim::TakeAll()
{
	TArray<float> Out = Saved;
	Reset();
	return Out;
}
