#include "ScrapSim.h"

#include "HordeSim.h"

namespace ScrapSimPriv
{
	constexpr float HopSpeed = 420.f;
	constexpr float Acceleration = 3600.f;
	constexpr float MaxSpeed = 1800.f;
	constexpr float Size = 12.f;
}

FScrapSim::FScrapSim()
{
	Items.Reserve(MaxPieces);
	Reset();
}

void FScrapSim::Reset()
{
	Items.Reset();
	Random.Initialize(77);
}

void FScrapSim::Drop(const FVector2f& Position)
{
	for (int32 Index = 0; Index < MagnetRules::Pieces && Items.Num() < MaxPieces; ++Index)
	{
		const float Angle = Random.FRandRange(0.f, UE_TWO_PI);
		FScrap& Item = Items.AddDefaulted_GetRef();
		Item.Position = Position;
		Item.Velocity = FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * (ScrapSimPriv::HopSpeed * Random.FRandRange(0.4f, 1.f));
		Item.Variation = Random.FRand();
	}
}

int32 FScrapSim::Step(float DeltaSeconds, FHordeSim& Horde, bool bActive)
{
	using namespace ScrapSimPriv;
	if (!(DeltaSeconds > 0.f)) { return 0; }
	constexpr float Limit = Hordespill::ArenaHalfSize - Size;
	int32 Hits = 0;
	for (int32 Index = Items.Num() - 1; Index >= 0; --Index)
	{
		FScrap& Item = Items[Index];
		Item.Age += DeltaSeconds;
		if (Item.Age < HopTime)
		{
			Item.Position += Item.Velocity * DeltaSeconds;
			Item.Position.X = FMath::Clamp(Item.Position.X, -Limit, Limit);
			Item.Position.Y = FMath::Clamp(Item.Position.Y, -Limit, Limit);
			continue;
		}
		const int32 Target = bActive ? Horde.FindNearest(Item.Position, MagnetRules::ScrapRange, EHordeEffect::Magnetized) : INDEX_NONE;
		if (Target == INDEX_NONE)
		{
			Item.Speed = 0.f;
			if (Item.Age >= MagnetRules::ScrapLife) { Items.RemoveAtSwap(Index, EAllowShrinking::No); }
			continue;
		}
		Item.Speed = FMath::Min(Item.Speed + Acceleration * DeltaSeconds, MaxSpeed);
		const FVector2f ToTarget = Horde.GetPosition(Target) - Item.Position;
		const float Distance = FMath::Sqrt(ToTarget.SizeSquared());
		const float Move = Item.Speed * DeltaSeconds;
		// Move telles med, saa den ikke flyr forbi ved lav bildefrekvens.
		if (Distance > Horde.GetRadius(Target) + Size + Move)
		{
			Item.Velocity = ToTarget * (Item.Speed / Distance);
			Item.Position += ToTarget * (Move / Distance);
			continue;
		}
		const FVector2f Direction = Distance > UE_KINDA_SMALL_NUMBER ? ToTarget * (1.f / Distance) : FVector2f(1.f, 0.f);
		// Uten effekt, saa skrapet ikke holder magnetismen i gang av seg selv.
		Horde.HitOne(Target, Direction, MagnetRules::ScrapDamage * Horde.GetEffectStrength(), MagnetRules::ScrapKnockback, EHordeEffect::None, EHordeDamage::Effect);
		++Hits;
		Items.RemoveAtSwap(Index, EAllowShrinking::No);
	}
	return Hits;
}
