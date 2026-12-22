#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FlowerSim.h"
#include "HordeSim.h"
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
	/** For evnene til Juniper, som planter og plukker. */
	FFlowerSim& EditFlowers() { return Flowers; }

	/** Farge og glow paa en fiende med disse effektene. Base er fargen uten. */
	static FLinearColor TintBody(const FLinearColor& Base, bool bBurning, int32 Charges, bool bRooted, float& OutGlow);

protected:
	virtual void BeginPlay() override;

private:
	/** Fast pool av en grunnform. Ubrukte har skala 0. */
	struct FPool
	{
		UInstancedStaticMeshComponent* Mesh = nullptr;
		TArray<FTransform> Transforms;
		TArray<float> Data;
		int32 Used = 0;
		int32 LastUsed = 0;
	};

	struct FWaveLook
	{
		FHordeWave Wave;
		float Age = 0.f;
	};

	UInstancedStaticMeshComponent* MakeMesh(const TCHAR* Name);
	static void SetUp(FPool& Pool, UInstancedStaticMeshComponent* Mesh, const TCHAR* MeshPath, int32 Count);
	static void Push(FPool& Pool, const FVector& Location, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float Glow);
	static void Flush(FPool& Pool);

	void DrawEnemies(const FHordeSim& Horde);
	void DrawWaves();
	void DrawFlowers();

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BallMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;

	FPool Balls;
	FPool Cones;
	FFlowerSim Flowers;
	TArray<FWaveLook> Waves;
	float Clock = 0.f;
};
