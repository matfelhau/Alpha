#include "FrozenSim.h"

#include "../HordeSim.h"

bool FFrozenSim::HasAtLeast(const FHordeSim& Horde, EHordeEffect Wanted, int32 Count)
{
	for (int32 Index = 0; Index < Horde.Num(); ++Index)
	{
		if (Horde.HasEffect(Index, Wanted) && Horde.IsAlive(Index) && --Count <= 0) { return true; }
	}
	return false;
}

bool FFrozenSim::Begin(FHordeSim& Horde, EHordeEffect InEffect, const FVector2f& Center)
{
	Reset();
	Effect = InEffect;
	Age = 0.f;
	for (int32 Index = 0; Index < Horde.Num(); ++Index)
	{
		if (!Horde.HasEffect(Index, Effect) || !Horde.IsAlive(Index)) { continue; }
		const FVector2f& Place = Horde.GetPosition(Index);
		Frozen.Add({ Horde.GetState(Index).Slot, Place, Settings.FreezeTime + FMath::Min(Settings.MaxSpread, FMath::Sqrt(FVector2f::DistSquared(Place, Center)) / Settings.Speed) });
		// Paa nytt, saa den ikke gaar ut mens de staar stille.
		Horde.ApplyEffect(Index, Effect);
	}
	Frozen.Sort([](const FFrozen& A, const FFrozen& B) { return A.Time < B.Time; });
	return Frozen.Num() > 0;
}

void FFrozenSim::Step(float DeltaSeconds, FHordeSim& Horde, float Factor, EHordeDamage Source, TFunctionRef<void(const FVector2f&)> OnStruck)
{
	if (!IsRunning() || !(DeltaSeconds > 0.f)) { return; }
	Age += DeltaSeconds;
	TBitArray<> Held;
	TBitArray<> Due;
	Held.Init(false, FHordeSim::MaxSlots);
	Due.Init(false, FHordeSim::MaxSlots);
	while (IsRunning() && Frozen[Next].Time <= Age) { Due[Frozen[Next++].Slot] = true; }
	for (const FFrozen& One : GetFrozen()) { Held[One.Slot] = true; }
	for (int32 Index = 0; Index < Horde.Num(); ++Index)
	{
		FHordeEnemyState& State = Horde.EditState(Index);
		// En ny fiende kan ha faatt samme plass. Den har ikke effekten. De som nettopp doede, har ingen plass lenger.
		if (!Horde.IsAlive(Index) || (!Held[State.Slot] && !Due[State.Slot]) || !Horde.HasEffect(Index, Effect)) { continue; }
		if (Held[State.Slot])
		{
			// Bosser og andre store gaar videre, som ved vanlige treff.
			if (!EnemyKinds::IsLarge(State.Kind)) { State.Stun = FMath::Max(State.Stun, 0.1f); }
			continue;
		}
		OnStruck(Horde.GetPosition(Index));
		// Den som eier horden gir EXP for drapene i neste bilde.
		Horde.HitOne(Index, FVector2f(0.f, 0.f), Settings.GetDamage(State.MaxHealth, Factor, EnemyKinds::IsBoss(State.Kind)), 0.f, EHordeEffect::None, Source);
	}
}
