#pragma once

#include "HordespillTypes.h"

/**
 * Crushed (Gravity): fiendene dras mot hverandre, og tar mer skade jo tettere de staar.
 * Regler og tall, saa de kan testes alene. FHordeSim holder tiden for hver fiende.
 */
namespace CrushedRules
{
	inline constexpr float Time = 3.f;
	/** cm/s inn mot klyngen. Lavere enn farten til en vanlig fiende, saa horden fortsatt kommer. */
	inline constexpr float PullSpeed = 210.f;
	/** Draget avtar over dette siste stykket, saa klyngen ikke rister. */
	inline constexpr float PullFade = 150.f;

	/** Ekstra skade for hver knuste nabo, og flest som teller. */
	inline constexpr float BonusPerNeighbour = 0.15f;
	inline constexpr int32 MaxNeighbours = 6;
	/** Taket naar effekten er styrket. */
	inline constexpr float MaxBonus = 1.5f;
	/** Naboer teller innenfor saa mange ganger avstanden der de saa vidt beroerer hverandre. */
	inline constexpr float NeighbourReach = 1.3f;

	/** Ganges med skaden. Strength er styrken fra kort. */
	inline float GetDamageFactor(int32 Neighbours, float Strength)
	{
		return 1.f + FMath::Min(BonusPerNeighbour * FMath::Clamp(Neighbours, 0, MaxNeighbours) * FMath::Max(0.f, Strength), MaxBonus);
	}
}

/**
 * Tyngdepunktene til de knuste fiendene, samlet i grove ruter. Hver fiende ser bare paa ni ruter,
 * saa prisen oeker jevnt med antallet og ingen fiender sammenlignes med hverandre.
 */
class FGravityField
{
public:
	void Reset();
	void Add(const FVector2f& Position);
	/** Farten inn mot klyngen for en som selv er lagt til. Aldri naermere spilleren, saa klyngen ikke dyttes paa henne. */
	FVector2f GetPull(const FVector2f& Position, const FVector2f& PlayerPosition) const;

private:
	static constexpr float BlockSize = 330.f;
	static constexpr int32 Width = static_cast<int32>(2.f * Hordespill::ArenaHalfSize / BlockSize) + 1;
	static int32 Coord(float Value);

	struct FBlock
	{
		FVector2f Sum = FVector2f(0.f, 0.f);
		int32 Count = 0;
	};
	FBlock Blocks[Width * Width];
};
