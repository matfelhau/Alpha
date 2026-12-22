#include "WildfireSim.h"

#include "FlowerSim.h"
#include "HordeSim.h"

FWildfireSim::FWildfireSim()
{
	Burning.Reserve(MaxBurning);
}

void FWildfireSim::Reset()
{
	Burning.Reset();
	UntilHurt = 0.f;
}

bool FWildfireSim::IsBurning(int32 Id) const
{
	for (const FBurningFlower& Fire : Burning)
	{
		if (Fire.Id == Id) { return true; }
	}
	return false;
}

int32 FWildfireSim::Ignite(const FVector2f& Center, float Radius, const FFlowerSim& Flowers)
{
	int32 Lit = 0;
	for (const FFlower& Flower : Flowers.GetFlowers())
	{
		if (Burning.Num() >= MaxBurning) { break; }
		if (Flower.IsWilting() || FVector2f::DistSquared(Flower.Position, Center) > Radius * Radius || IsBurning(Flower.Id)) { continue; }
		FBurningFlower Fire;
		Fire.Id = Flower.Id;
		Fire.Position = Flower.Position;
		Burning.Add(Fire);
		++Lit;
	}
	return Lit;
}

void FWildfireSim::Step(float DeltaSeconds, FFlowerSim& Flowers, FHordeSim& Horde, bool bActive)
{
	using namespace WildfireRules;
	if (!(DeltaSeconds > 0.f)) { return; }
	if (Burning.Num() == 0)
	{
		UntilHurt = 0.f;
		return;
	}
	// Bare dem som brant da steget startet. De nye bakerst eldes foerst i neste.
	for (int32 Index = Burning.Num() - 1; Index >= 0; --Index)
	{
		Burning[Index].Age += DeltaSeconds;
		if (Burning[Index].Age >= SpreadTime && !Burning[Index].bSpread)
		{
			Burning[Index].bSpread = true;
			const FVector2f From = Burning[Index].Position;
			Ignite(From, SpreadRadius, Flowers);
		}
		if (Burning[Index].Age >= BurnTime)
		{
			Flowers.Pick(Burning[Index].Id);
			Burning.RemoveAt(Index, EAllowShrinking::No);
		}
	}

	UntilHurt -= DeltaSeconds;
	if (UntilHurt > 0.f) { return; }
	UntilHurt = FMath::Max(0.f, UntilHurt + HurtInterval);
	if (!bActive) { return; }
	Struck.Init(false, EnemyKinds::TotalSlots);
	for (const FBurningFlower& Fire : Burning)
	{
		Horde.HitInCircle(Fire.Position, HurtRadius, Damage * Horde.GetEffectStrength() * Horde.GetReactionStrength(EHordeReaction::Wildfire), 0.f, EHordeEffect::Burning, Struck, [](const FHordeSimHit&) {}, EHordeDamage::Effect);
	}
}
