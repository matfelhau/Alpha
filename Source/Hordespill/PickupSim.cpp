#include "PickupSim.h"

#include "HordespillTypes.h"

namespace PickupSimPriv
{
	constexpr float PullStartSpeed = 350.f;
	/** Farten oeker hele tiden, saa ingenting kan loepes fra. */
	constexpr float PullAcceleration = 2600.f;
	constexpr float HopSpeed = 260.f;

	const FPickupRules PickupRules[static_cast<int32>(EPickupType::Count)] = {
		{ 260.f, 48.f, true }, // Exp
		{ 130.f, 60.f, false }, // Lodestone
	};
}

const FPickupRules& FPickupSim::GetRules(EPickupType Type)
{
	return PickupSimPriv::PickupRules[static_cast<int32>(Type)];
}

void FPickupSim::Reset()
{
	Items.Reset();
	MergeCursor = 0;
	Called = 0;
}

int32 FPickupSim::PullAll()
{
	Called = 0;
	for (FPickup& Item : Items)
	{
		if (Item.Type != EPickupType::Exp) { continue; }
		++Called;
		// Kalles den to ganger, gjelder den foerste fristen.
		if (!Item.bCalled) { Item.CallTime = 0.f; }
		Item.bCalled = true;
	}
	return Called;
}

void FPickupSim::Drop(EPickupType Type, const FVector2f& Position, int32 Value)
{
	if (Value <= 0) { return; }
	if (Items.Num() >= MaxItems && GetRules(Type).bCanMerge)
	{
		for (int32 Try = 0; Try < Items.Num(); ++Try)
		{
			MergeCursor = (MergeCursor + 1) % Items.Num();
			if (Items[MergeCursor].Type == Type) { Items[MergeCursor].Value += Value; return; }
		}
	}
	// Det som ikke kan slaas sammen er sjeldent, saa det faar plass uansett.
	FPickup& Item = Items.AddDefaulted_GetRef();
	const float Angle = Random.FRandRange(0.f, UE_TWO_PI);
	const float Speed = PickupSimPriv::HopSpeed * Random.FRandRange(0.3f, 1.f);
	Item.Type = Type;
	Item.Value = Value;
	Item.Position = Position;
	Item.Velocity = FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Speed;
}

void FPickupSim::DropSplit(EPickupType Type, const FVector2f& Position, int32 Value, float Spread)
{
	const int32 Pieces = FMath::Min(Value, MaxSplit);
	for (int32 Index = 0; Index < Pieces; ++Index)
	{
		// En alene ligger midt paa, flere ligger i ring.
		const float Angle = UE_TWO_PI * static_cast<float>(Index) / static_cast<float>(Pieces);
		const FVector2f Offset = FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * (Pieces > 1 ? Spread : 0.f);
		Drop(Type, Position + Offset, Value / Pieces + (Index < Value % Pieces ? 1 : 0));
	}
}

void FPickupSim::Step(float DeltaSeconds, const FVector2f& PlayerPosition, bool bCollect, TArray<FPickup>& Collected, float AttractFactor)
{
	using namespace PickupSimPriv;
	constexpr float Limit = Hordespill::ArenaHalfSize - 30.f;
	if (!bCollect) { Called = 0; }
	for (int32 Index = Items.Num() - 1; Index >= 0; --Index)
	{
		FPickup& Item = Items[Index];
		Item.Age += DeltaSeconds;
		Item.CallTime += Item.bCalled ? DeltaSeconds : 0.f;
		if (Item.Age < HopTime)
		{
			Item.Position += Item.Velocity * DeltaSeconds;
			Item.Position.X = FMath::Clamp(Item.Position.X, -Limit, Limit);
			Item.Position.Y = FMath::Clamp(Item.Position.Y, -Limit, Limit);
			continue;
		}
		if (!bCollect)
		{
			Item.PullTime = -1.f;
			Item.bCalled = false;
			continue;
		}

		const FPickupRules& Rules = GetRules(Item.Type);
		const FVector2f ToPlayer = PlayerPosition - Item.Position;
		const float DistanceSquared = ToPlayer.SizeSquared();
		if (Item.PullTime < 0.f)
		{
			if (!Item.bCalled && DistanceSquared > FMath::Square(Rules.AttractRadius * AttractFactor)) { continue; }
			Item.PullTime = 0.f;
		}
		Item.PullTime += DeltaSeconds;
		const float Distance = FMath::Sqrt(DistanceSquared);
		float Move = (PullStartSpeed + PullAcceleration * Item.PullTime) * DeltaSeconds;
		if (Item.bCalled)
		{
			// Det som ligger langt unna, faar akkurat den farten det trenger for aa rekke fristen.
			const float Left = PullAllSeconds - Item.CallTime + DeltaSeconds;
			Move = FMath::Max(Move, Distance * FMath::Min(1.f, DeltaSeconds / FMath::Max(Left, DeltaSeconds)));
		}
		// Move telles med, saa den ikke flyr forbi ved lav bildefrekvens.
		if (Distance <= Rules.CollectRadius + Move)
		{
			Called -= Item.bCalled ? 1 : 0;
			Collected.Add(Item);
			Items.RemoveAtSwap(Index, EAllowShrinking::No);
			continue;
		}
		Item.Position += ToPlayer * (Move / Distance);
	}
}

int32 FExpProgress::ToNext(int32 Level)
{
	// 5, 11, 18, 26, 35 ... Foerste nivaa kommer fort.
	const int32 Step = FMath::Max(Level, 1) - 1;
	return 5 + Step * 6 + Step * (Step - 1) / 2;
}

int32 FExpProgress::Add(int32 Amount)
{
	Exp += FMath::Max(Amount, 0);
	int32 Gained = 0;
	while (Exp >= ToNext(Level))
	{
		Exp -= ToNext(Level);
		++Level;
		++Gained;
	}
	return Gained;
}
