#include "BlazeSim.h"

#include "../HordeSim.h"

void FDashSim::Begin(const FVector2f& InDirection, float Distance, float Time)
{
	Left = FMath::Max(Time, 0.01f);
	Velocity = InDirection * (Distance / Left);
}

FVector2f FDashSim::Step(float DeltaSeconds)
{
	const float Used = FMath::Clamp(DeltaSeconds, 0.f, Left);
	Left -= Used;
	return Velocity * Used;
}

bool IsNearSegment(const FVector2f& Offset, const FVector2f& Along, float Reach)
{
	const float LengthSquared = Along.SizeSquared();
	const float Time = LengthSquared > UE_SMALL_NUMBER ? FMath::Clamp((Offset.X * Along.X + Offset.Y * Along.Y) / LengthSquared, 0.f, 1.f) : 0.f;
	return FVector2f::DistSquared(Offset, Along * Time) <= Reach * Reach;
}

bool FFlashpointSim::Begin(const FVector2f& Center, TArray<FVector2f>& Burning)
{
	Reset();
	if (Burning.Num() == 0) { return false; }
	Age = 0.f;
	Share = FMath::Min(1.f, static_cast<float>(Burning.Num()) / Settings.FullCount);
	for (TBitArray<>& Marks : Struck) { Marks.Init(false, FHordeSim::MaxSlots); }
	// De naermeste foerst, saa det er de lengst unna som mister sin egen naar det er for mange.
	Burning.Sort([&Center](const FVector2f& A, const FVector2f& B) { return FVector2f::DistSquared(A, Center) < FVector2f::DistSquared(B, Center); });
	for (const FVector2f& Place : Burning)
	{
		if (Blasts.Num() >= FFlashpointSettings::MaxBlasts) { break; }
		const bool bShared = Blasts.ContainsByPredicate([&](const FBlast& Blast) { return FVector2f::DistSquared(Blast.Position, Place) < Settings.Spacing * Settings.Spacing; });
		if (!bShared) { Blasts.Add({ Place, FMath::Min(Settings.MaxTime, FMath::Sqrt(FVector2f::DistSquared(Place, Center)) / Settings.Speed) }); }
	}
	return true;
}

void FFlashpointSim::Step(float DeltaSeconds, TFunctionRef<void(const FVector2f& Position, TBitArray<>& Struck)> Burst)
{
	if (!IsRunning() || !(DeltaSeconds > 0.f)) { return; }
	Age += DeltaSeconds;
	for (int32 Count = 0; Count < FFlashpointSettings::MaxPerFrame && IsRunning() && Blasts[Next].Time <= Age; ++Count)
	{
		const FBlast Blast = Blasts[Next];
		TBitArray<>& Marks = Struck[Next % FFlashpointSettings::MaxHits];
		++Next;
		Burst(Blast.Position, Marks);
	}
}
