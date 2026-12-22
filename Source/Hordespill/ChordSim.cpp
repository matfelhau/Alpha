#include "ChordSim.h"

void FChordSim::Play(const FVector2f& Center, int64 Beat, float Age, float Area, float Power, float Stop)
{
	if (Latest.Num() >= Settings.EncoreRings) { Latest.RemoveAt(0, EAllowShrinking::No); }
	Latest.Add({ Center, Beat, Area, Power, Stop });
	AddRing(Latest.Last(), Age);
}

void FChordSim::PlayDouble(float Age)
{
	if (Settings.DoubleEvery <= 0 || Latest.Num() == 0 || Latest.Last().Beat % Settings.DoubleEvery != 0) { return; }
	// Under 0 til den starter, som ekkoene.
	AddRing(Latest.Last(), 0.f).Age = Age - Settings.DoubleDelay;
}

int32 FChordSim::Encore()
{
	for (const FPlayed& Played : Latest)
	{
		FChordRing& Ring = AddRing(Played, 0.f);
		Ring.Source = EHordeDamage::Burst;
		Ring.Power *= Settings.EncorePower;
	}
	return Latest.Num();
}

void FChordSim::PlayTogether(const FVector2f& Center, int32 Count, float Area, EHordeDamage Source, float Power)
{
	// Litt ulik stoerrelse og farge, saa de synes som flere ringer.
	for (int32 Index = 0; Index < Count; ++Index) { AddRing({ Center, Index, Area * (1.f - 0.12f * Index), Settings.EncorePower * Power }, 0.f).Source = Source; }
}

FChordRing& FChordSim::AddRing(const FPlayed& From, float Age)
{
	FChordRing& Ring = Rings.AddDefaulted_GetRef();
	Ring.Center = From.Center;
	Ring.Beat = From.Beat;
	Ring.Area = From.Area;
	Ring.Power = From.Power;
	Ring.Stop = From.Stop;
	Ring.Age = FMath::Max(0.f, Age);
	Ring.Struck.Init(false, FHordeSim::MaxSlots);
	return Ring;
}

void FChordSim::PlayEchoes(int32 Count, float Delay, float Strength)
{
	if (Rings.Num() == 0) { return; }
	const FChordRing Source = Rings.Last();
	for (int32 Number = 1; Number <= Count; ++Number)
	{
		FChordRing& Echo = Rings.Add_GetRef(Source);
		Echo.Age = Source.Age - Delay * Number;
		Echo.Power = Source.Power * Strength;
	}
}

void FChordSim::Step(float DeltaSeconds, FStrike Strike)
{
	const float LastAge = GetReachTime() + Settings.FadeTime;
	for (int32 Index = Rings.Num() - 1; Index >= 0; --Index)
	{
		FChordRing& Ring = Rings[Index];
		// Slaar ogsaa i bildet der ringen naar helt ut, selv om bildet varer lenge.
		const bool bSpreading = Ring.Age <= GetReachTime();
		Ring.Age += FMath::Max(0.f, DeltaSeconds);
		if (bSpreading && HasStarted(Ring)) { Strike(Ring, GetRadius(Ring)); }
		if (Ring.Age >= LastAge) { Rings.RemoveAt(Index); }
	}
}
