#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArenaActor.generated.h"

class UDirectionalLightComponent;
class UInstancedStaticMeshComponent;
class UPostProcessComponent;

/** Gulv, kant, pynt, lys og post process for hele arenaen. Spawnes i origo. */
UCLASS()
class HORDESPILL_API AArenaActor : public AActor
{
	GENERATED_BODY()

public:
	AArenaActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	/** Fast eksponering og farger uten filmkurve. Brukes av alle kartene. */
	static void SetUpPostProcess(struct FPostProcessSettings& PP);

private:
	void BuildFloor();
	void BuildWalls();
	void BuildLanterns();
	void BuildStones();

	/** Flate former paa gulvet, uten skygge. */
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> FloorPlanes;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> FloorDiscs;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Cubes;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Cylinders;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Cones;
	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Spheres;

	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY()
	TObjectPtr<UPostProcessComponent> PostProcess;
};
