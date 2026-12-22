#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Evner/FormPool.h"
#include "FlowerSim.h"
#include "HordeSim.h"
#include "ScrapSim.h"
#include "SteamSim.h"
#include "WildfireSim.h"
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
	void AddEcho(const FHordeEcho& Echo);
	/** Awakening: flammen som hopper, og en rotfestet som sprekker. */
	void AddLeap(const FHordeLeap& Leap);
	void AddBurst(const FVector2f& Center);
	/** En gang per rute, etter at fiendene er flyttet. */
	void Update(float DeltaSeconds, const FHordeSim& Horde, const FScrapSim& Scrap, const FWildfireSim& Wildfire, const FSteamSim& Steam);

	const FFlowerSim& GetFlowers() const { return Flowers; }
	/** For evnene til Juniper, som planter og plukker. */
	FFlowerSim& EditFlowers() { return Flowers; }

	/** Farge og glow paa en fiende med disse effektene. Base er fargen uten. */
	static FLinearColor TintBody(const FLinearColor& Base, const FShownEffects& On, float& OutGlow);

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

	struct FEchoLook
	{
		FHordeEcho Echo;
		float Age = 0.f;
	};

	struct FLeapLook
	{
		FHordeLeap Leap;
		float Age = 0.f;
	};

	struct FBurstLook
	{
		FVector2f Center = FVector2f(0.f, 0.f);
		float Age = 0.f;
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
	void DrawEchoes();
	void DrawLeaps();
	void DrawBursts();
	void DrawScrap(const FScrapSim& Scrap);
	void DrawFlowers();
	void DrawWildfire(const FWildfireSim& Wildfire);
	void DrawSteam(const FSteamSim& Steam);

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BallMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;
	/** Rankene til Rooted, smaa og store, og ringen til Resonance i flere tykkelser. */
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> RootMeshes;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> WaveMeshes;

	FPool Balls;
	FPool Cones;
	TArray<FFormPool> Roots;
	TArray<FFormPool> WaveForms;
	FFlowerSim Flowers;
	TArray<FWaveLook> Waves;
	TArray<FEchoLook> Echoes;
	TArray<FLeapLook> Leaps;
	TArray<FBurstLook> Bursts;
	float Clock = 0.f;
};
