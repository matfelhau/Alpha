#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FlowerSim.h"
#include "HordeSim.h"
#include "InstancePool.h"
#include "EffectManager.generated.h"

class UInstancedStaticMeshComponent;

/** Tegner effektene paa fiendene, sjokkboelgene og blomstene. Eies og drives av AHordeManager. */
UCLASS()
class HORDESPILL_API AEffectManager : public AActor
{
	GENERATED_BODY()

public:
	AEffectManager();

	void ResetForRun();
	void AddFlower(const FVector2f& Position) { Flowers.Plant(Position); }
	void AddWave(const FHordeWave& Wave);
	/** En gang per rute, etter at fiendene er flyttet. */
	void Update(float DeltaSeconds, const FHordeSim& Horde);

	const FFlowerSim& GetFlowers() const { return Flowers; }

	/** Farge og glow paa en fiende med disse effektene. Base er fargen uten. */
	static FLinearColor TintBody(const FLinearColor& Base, bool bBurning, int32 Charges, bool bRooted, float& OutGlow);

protected:
	virtual void BeginPlay() override;

private:
	struct FWaveLook
	{
		FHordeWave Wave;
		float Age = 0.f;
	};

	void DrawEnemies(const FHordeSim& Horde);
	void DrawWaves();
	void DrawFlowers();

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BallMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;

	FInstancePool Balls;
	FInstancePool Cones;
	FFlowerSim Flowers;
	TArray<FWaveLook> Waves;
	float Clock = 0.f;
};
