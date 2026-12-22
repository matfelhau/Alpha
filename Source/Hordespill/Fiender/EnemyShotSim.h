#pragma once

#include "CoreMinimal.h"
#include "EnemyKinds.h"
#include "Templates/Function.h"

/** En kule fra en fiende. XY i cm. Langsom og synlig, saa den kan gaas unna. */
struct FEnemyShot
{
	FVector2f Position = FVector2f(0.f, 0.f);
	FVector2f Velocity = FVector2f(0.f, 0.f);
	float Radius = 24.f;
	float Damage = 8.f;
	/** Sekunder igjen. */
	float Life = 6.f;
	float Age = 0.f;
	/** Den som skjoet. */
	EHordeKind Kind = EHordeKind::Count;
};

/** Alle fiendekulene, felles for monstre og bosser. Ren C++. */
class FEnemyShotSim
{
public:
	static constexpr int32 MaxShots = 400;

	void Reset() { Shots.Reset(); }
	/** false naar det er fullt. */
	bool Add(const FEnemyShot& Shot);
	/** Flytter kulene. OnHit kalles for hver som naar spilleren, og returnerer true hvis kula er brukt opp. bCanHit = false etter doeden. */
	void Step(float DeltaSeconds, const FVector2f& PlayerPosition, bool bCanHit, TFunctionRef<bool(const FEnemyShot&)> OnHit);

	const TArray<FEnemyShot>& GetShots() const { return Shots; }

private:
	TArray<FEnemyShot> Shots;
};
