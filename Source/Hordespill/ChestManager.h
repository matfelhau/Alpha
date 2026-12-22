#pragma once

#include "CoreMinimal.h"
#include "ChestSim.h"
#include "GameFramework/Actor.h"
#include "ChestManager.generated.h"

class AHordeGameMode;
class UInstancedStaticMeshComponent;

/** Kistene bossene slipper. Deler ut powerupene naar spilleren kommer bort, og viser dem i menyen. Eies og drives av AHordeManager. */
UCLASS()
class HORDESPILL_API AChestManager : public AActor
{
	GENERATED_BODY()

public:
	AChestManager();

	void ResetForRun();
	void Drop(const FVector2f& Position, EHordeKind Boss) { Sim.Drop(Position, Boss); }
	/** Kistene som ligger igjen paa banen. */
	const TArray<FHordeChest>& GetChests() const { return Sim.GetChests(); }
	/** bCanOpen er sant mens runden er i gang. */
	void Update(float DeltaSeconds, const FVector2f& Player, bool bCanOpen, const AHordeGameMode& GameMode);

protected:
	virtual void BeginPlay() override;

private:
	static constexpr int32 NumShapes = 3;
	static constexpr int32 PerChest = 16;

	void Open(int32 Count, const FHordeChest& Chest, const AHordeGameMode& GameMode);
	/** Alle kistene som kan aapnes, skal ogsaa synes. */
	void MakeRoom(int32 Chests);
	void Draw();
	void DrawChest(const FHordeChest& Chest);
	/** Shape: 0 kube, 1 sylinder, 2 kjegle. */
	void Part(int32 Shape, const FVector& Location, const FVector& Diameter, const FQuat& Rotation, const FColor& Color, float Glow = 0.f);

	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Meshes;

	FChestSim Sim;
	TArray<FTransform> Places[NumShapes];
	TArray<float> Data[NumShapes];
	int32 Used[NumShapes] = {};
	/** Saa mange kister det er tegneplass til. */
	int32 Room = 0;
	bool bWasDrawn = false;
	float Clock = 0.f;
	int32 RunSeed = 1;
};
