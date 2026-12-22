#include "RainSim.h"

namespace
{
	/** Kortere enn dette mellom to bilder er gange, ogsaa i et tregt bilde. */
	constexpr float MaxGap = 420.f;

	float Cross(const FVector2f& A, const FVector2f& B) { return A.X * B.Y - A.Y * B.X; }
}

void FPuddleSim::Step(float DeltaSeconds, const FVector2f& Player, bool bWalking)
{
	const float Delta = FMath::Max(0.f, DeltaSeconds);
	for (FPuddle& Puddle : Puddles) { Puddle.Age += Delta; }
	// De ligger i den rekkefoelgen de ble lagt, saa de eldste er alltid foerst.
	int32 Dry = 0;
	while (Dry < Puddles.Num() && Puddles[Dry].Age >= Drizzle.PuddleTime) { ++Dry; }
	if (!bWalking)
	{
		if (Dry > 0) { Puddles.RemoveAt(0, Dry, EAllowShrinking::No); }
		return;
	}
	if (Puddles.Num() - Dry >= MaxPuddles) { ++Dry; }
	if (Dry > 0) { Puddles.RemoveAt(0, Dry, EAllowShrinking::No); }
	if (Puddles.Num() == 0)
	{
		Puddles.Add({ Player, 0.f, true });
		return;
	}
	const FVector2f Last = Puddles.Last().Position;
	const float Distance = FMath::Sqrt(FVector2f::DistSquared(Last, Player));
	if (Distance > MaxGap)
	{
		Puddles.Add({ Player, 0.f, true });
		return;
	}
	// Like tett ved alle bildefrekvenser.
	const int32 Count = FMath::FloorToInt32(Distance / Drizzle.PuddleSpacing);
	const FVector2f Way = Count > 0 ? (Player - Last) * (Drizzle.PuddleSpacing / Distance) : FVector2f(0.f, 0.f);
	for (int32 Index = 1; Index <= Count && Puddles.Num() < MaxPuddles; ++Index) { Puddles.Add({ Last + Way * static_cast<float>(Index), 0.f, false }); }
}

float FPuddleSim::GetArea(int32 First) const
{
	float Twice = 0.f;
	const FVector2f& Start = Puddles[First].Position;
	for (int32 Index = First + 1; Index + 1 < Puddles.Num(); ++Index) { Twice += Cross(Puddles[Index].Position - Start, Puddles[Index + 1].Position - Start); }
	return FMath::Abs(Twice) * 0.5f;
}

int32 FPuddleSim::FindRing(const FVector2f& Player) const
{
	int32 Best = INDEX_NONE;
	float Largest = Stillwater.MinArea;
	for (int32 Index = Puddles.Num() - 1; Index >= 0; --Index)
	{
		if (Puddles.Num() - Index >= Stillwater.MinPuddles && FVector2f::DistSquared(Puddles[Index].Position, Player) <= Stillwater.CloseDistance * Stillwater.CloseDistance)
		{
			const float Area = GetArea(Index);
			if (Area >= Largest)
			{
				Largest = Area;
				Best = Index;
			}
		}
		if (Puddles[Index].bFirst) { break; }
	}
	return Best;
}

bool FPuddleSim::Close(const FVector2f& Player)
{
	const int32 First = FindRing(Player);
	if (First == INDEX_NONE) { return false; }
	Lake.Reset();
	LakeCenter = FVector2f(0.f, 0.f);
	for (int32 Index = First; Index < Puddles.Num(); ++Index)
	{
		Lake.Add(Puddles[Index].Position);
		LakeCenter += Puddles[Index].Position;
	}
	LakeCenter = LakeCenter * (1.f / Lake.Num());
	float Farthest = 0.f;
	for (const FVector2f& Corner : Lake) { Farthest = FMath::Max(Farthest, FVector2f::DistSquared(Corner, LakeCenter)); }
	LakeRadius = FMath::Sqrt(Farthest);
	LakeAge = 0.f;
	SinceStrike = Stillwater.Interval;
	// Dammene ble til innsjoeen, saa neste ring maa gaas paa nytt.
	Puddles.Reset();
	return true;
}

void FPuddleSim::StepLake(float DeltaSeconds, TFunctionRef<void()> Strike)
{
	if (!HasLake() || !(DeltaSeconds > 0.f)) { return; }
	const float Used = FMath::Min(DeltaSeconds, Stillwater.Time - LakeAge);
	LakeAge += Used;
	SinceStrike += Used;
	for (int32 Count = 0; Count < 4 && SinceStrike >= Stillwater.Interval; ++Count)
	{
		SinceStrike -= Stillwater.Interval;
		Strike();
	}
	if (LakeAge >= Stillwater.Time)
	{
		LakeAge = -1.f;
		Lake.Reset();
	}
}

bool FPuddleSim::IsInLake(const FVector2f& Point, float Radius) const
{
	bool bInside = false;
	for (int32 Index = 0, Before = Lake.Num() - 1; Index < Lake.Num(); Before = Index++)
	{
		const FVector2f& A = Lake[Index];
		const FVector2f& B = Lake[Before];
		const FVector2f Side = B - A;
		const FVector2f Offset = Point - A;
		const float Along = FMath::Clamp((Offset.X * Side.X + Offset.Y * Side.Y) / FMath::Max(Side.SizeSquared(), 1.f), 0.f, 1.f);
		if (FVector2f::DistSquared(Offset, Side * Along) <= Radius * Radius) { return true; }
		if ((A.Y > Point.Y) != (B.Y > Point.Y) && Point.X < A.X + (Point.Y - A.Y) * Side.X / Side.Y) { bInside = !bInside; }
	}
	return bInside;
}

float FPuddleSim::GetLakeSize() const
{
	if (!HasLake()) { return 0.f; }
	return FMath::Min(1.f, LakeAge / 0.35f) * FMath::Clamp((Stillwater.Time - LakeAge) / 0.5f, 0.f, 1.f);
}

void FFrostSim::Begin(const FVector2f& Center, TArray<FFrozen>&& Wet)
{
	Frozen = MoveTemp(Wet);
	Next = 0;
	Age = 0.f;
	for (FFrozen& One : Frozen) { One.Time = Settings.FreezeTime + FMath::Min(Settings.MaxSpread, FMath::Sqrt(FVector2f::DistSquared(One.Position, Center)) / Settings.Speed); }
	Frozen.Sort([](const FFrozen& A, const FFrozen& B) { return A.Time < B.Time; });
}

void FFrostSim::Step(float DeltaSeconds, TFunctionRef<void(const FFrozen&)> Shatter)
{
	if (!IsRunning() || !(DeltaSeconds > 0.f)) { return; }
	Age += DeltaSeconds;
	while (IsRunning() && Frozen[Next].Time <= Age) { Shatter(Frozen[Next++]); }
}
