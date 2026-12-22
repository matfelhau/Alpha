#pragma once

#include "CoreMinimal.h"
#include "../InstancePool.h"
#include "GameFramework/Actor.h"
#include "GardenSim.h"
#include "GardenManager.generated.h"

/** Overgrowth og Harvest, evnene til Juniper. Blomstene selv ligger i AEffectManager, og utloeses av AAbilityManager. */
UCLASS()
class HORDESPILL_API AGardenManager : public AActor
{
	GENERATED_BODY()

public:
	AGardenManager();
	virtual void Tick(float DeltaSeconds) override;
	void ResetForRun();

	void Overgrow(const FVector2f& Center, EHordeDamage Source = EHordeDamage::Trail);
	/** false naar ingen blomster staar. */
	bool Harvest(const FVector2f& Player);
	/** Blomster som staar naa. */
	int32 GetFlowerCount() const;

	/** Ved rundestart, med talentene. */
	void SetSettings(const FOvergrowthSettings& Vines, const FHarvestSettings& Harvesting) { Overgrowth.SetSettings(Vines); Chain.SetSettings(Harvesting); }
	const FOvergrowthSettings& GetOvergrowth() const { return Overgrowth.GetSettings(); }
	const FHarvestSettings& GetHarvest() const { return Chain.GetSettings(); }

protected:
	virtual void BeginPlay() override;

private:
	/** En blomst som gaar av. Skaden er gjort i det den starter. */
	struct FBloomLook
	{
		FVector2f Center = FVector2f(0.f, 0.f);
		float Radius = 0.f;
		float Age = 0.f;
	};

	/** null foer horden er klar. */
	FFlowerSim* FindFlowers() const;
	void DrawVines(const FFlowerSim& Garden);
	void DrawBlooms();

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BallMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;

	FInstancePool Balls;
	FInstancePool Cones;
	FOvergrowthSim Overgrowth;
	FHarvestSim Chain;
	TArray<FBloomLook> Blooms;
	/** Reach gjoer alt stoerre. */
	float AreaScale = 1.f;
	float Clock = 0.f;
	EHordeDamage VineSource = EHordeDamage::Trail;
	bool bLinked = false;
};
