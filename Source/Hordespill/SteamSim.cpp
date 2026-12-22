#include "SteamSim.h"

#include "HordeSim.h"

FSteamSim::FSteamSim()
{
	Clouds.Reserve(MaxClouds);
}

void FSteamSim::Reset()
{
	Clouds.Reset();
	UntilHurt = 0.f;
	Reach = 1.f;
}

void FSteamSim::Add(const FVector2f& Position)
{
	using namespace SteamRules;
	int32 Oldest = 0;
	for (int32 Index = 0; Index < Clouds.Num(); ++Index)
	{
		if (FVector2f::DistSquared(Clouds[Index].Position, Position) <= JoinRadius * JoinRadius)
		{
			Clouds[Index].Left = Life;
			return;
		}
		if (Clouds[Index].Left < Clouds[Oldest].Left) { Oldest = Index; }
	}
	if (Clouds.Num() >= MaxClouds) { Clouds.RemoveAtSwap(Oldest, EAllowShrinking::No); }
	FSteamCloud Cloud;
	Cloud.Position = Position;
	Clouds.Add(Cloud);
}

void FSteamSim::Step(float DeltaSeconds, FHordeSim& Horde, bool bActive)
{
	using namespace SteamRules;
	if (!(DeltaSeconds > 0.f)) { return; }
	for (int32 Index = Clouds.Num() - 1; Index >= 0; --Index)
	{
		Clouds[Index].Age += DeltaSeconds;
		Clouds[Index].Left -= DeltaSeconds;
		if (Clouds[Index].Left <= 0.f) { Clouds.RemoveAtSwap(Index, EAllowShrinking::No); }
	}
	// Slagene gaar videre uten skyer, saa en ny sky midt i ventetiden ikke gir ekstra slag.
	UntilHurt = FMath::Max(0.f, UntilHurt - DeltaSeconds);
	if (Clouds.Num() == 0 || UntilHurt > 0.f) { return; }
	UntilHurt = HurtInterval;
	if (!bActive) { return; }
	Struck.Init(false, EnemyKinds::TotalSlots);
	const float Hurt = Damage * Horde.GetEffectStrength() * Horde.GetReactionStrength(EHordeReaction::Steam);
	// Uten effekt, saa dampen ikke lager mer damp.
	for (const FSteamCloud& Cloud : Clouds) { Horde.HitInCircle(Cloud.Position, GetRadius(), Hurt, 0.f, EHordeEffect::None, Struck, [](const FHordeSimHit&) {}, EHordeDamage::Effect); }
}
