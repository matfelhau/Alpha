#pragma once

#include "CoreMinimal.h"
#include "ArenaLook.h"
#include "GameFramework/Actor.h"
#include "ArenaActor.generated.h"

class UDirectionalLightComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;

/** Gulv, kant, pynt, lys og post process for hele arenaen. Utseendet er data i ArenaLook.cpp. Spawnes i origo. */
UCLASS()
class HORDESPILL_API AArenaActor : public AActor
{
	GENERATED_BODY()

public:
	AArenaActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Bygger arenaen paa nytt med neste utseende. */
	void NextLook();
	void SetLook(int32 Index);

private:
	void BuildFloor(const FArenaLook& Look);
	void BuildGround(const FArenaLook& Look);
	void BuildWalls(const FArenaLook& Look);
	void BuildLanterns(const FArenaLook& Look);
	void BuildSurroundings(const FArenaLook& Look);
	void BuildGate(const FArenaLook& Look);
	void AddPart(const FArenaLook& Look, EArenaPart Part, const FTransform& Place, FRandomStream& Random);

	int32 LookIndex = 0;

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
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ToonLook;
};
