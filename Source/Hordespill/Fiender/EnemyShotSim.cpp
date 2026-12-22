#include "EnemyShotSim.h"

#include "../HordespillTypes.h"

bool FEnemyShotSim::Add(const FEnemyShot& Shot)
{
	if (Shots.Num() >= MaxShots) { return false; }
	Shots.Add(Shot);
	return true;
}

void FEnemyShotSim::Step(float DeltaSeconds, const FVector2f& PlayerPosition, bool bCanHit, TFunctionRef<bool(const FEnemyShot&)> OnHit)
{
	if (!(DeltaSeconds > 0.f)) { return; }
	const float Edge = Hordespill::ArenaHalfSize + 200.f;
	for (int32 Index = Shots.Num() - 1; Index >= 0; --Index)
	{
		FEnemyShot& Shot = Shots[Index];
		const FVector2f Start = Shot.Position;
		const FVector2f Delta = Shot.Velocity * DeltaSeconds;
		Shot.Position += Delta;
		Shot.Age += DeltaSeconds;
		Shot.Life -= DeltaSeconds;

		// Naermeste punkt paa strekket, saa kula ikke hopper over spilleren i et hakk.
		const float LengthSquared = Delta.SizeSquared();
		const FVector2f ToPlayer = PlayerPosition - Start;
		const float Along = LengthSquared > 0.f ? FMath::Clamp((ToPlayer.X * Delta.X + ToPlayer.Y * Delta.Y) / LengthSquared, 0.f, 1.f) : 0.f;
		const float Reach = Shot.Radius + Hordespill::PlayerRadius;
		const bool bTouches = FVector2f::DistSquared(Start + Delta * Along, PlayerPosition) <= Reach * Reach;

		const bool bUsed = bCanHit && bTouches && OnHit(Shot);
		const bool bGone = Shot.Life <= 0.f || FMath::Abs(Shot.Position.X) > Edge || FMath::Abs(Shot.Position.Y) > Edge;
		if (bUsed || bGone) { Shots.RemoveAtSwap(Index, EAllowShrinking::No); }
	}
}
