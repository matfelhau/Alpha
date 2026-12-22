#pragma once

#include "CoreMinimal.h"
#include "../HordeSim.h"
#include "../InstancePool.h"
#include "GameFramework/Actor.h"
#include "PetalSim.h"
#include "PetalManager.generated.h"

/** Petal Ring, Safe Garden og Golden Hour, angrepet og evnene til Clementine. Evnene utloeses av AAbilityManager. */
UCLASS()
class HORDESPILL_API APetalManager : public AActor
{
	GENERATED_BODY()

public:
	APetalManager();
	virtual void Tick(float DeltaSeconds) override;
	void ResetForRun();

	void GrowGarden(const FVector2f& Center, EHordeDamage Source = EHordeDamage::Trail);
	/** false naar ingen blomster staar. */
	bool RaiseStorm(const FVector2f& Player);

	const FSafeGardenSettings& GetGarden() const { return Garden.GetSettings(); }
	const FGoldenHourSettings& GetStorm() const { return Storm.GetSettings(); }

protected:
	virtual void BeginPlay() override;

private:
	/** null foer horden er klar. */
	FFlowerSim* FindFlowers() const;
	void DrawRings(const FVector2f& Player);
	void DrawGarden();
	void DrawStorm();

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BallMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;

	FInstancePool Balls;
	FInstancePool Cones;
	FPetalRingSim Rings;
	FSafeGardenSim Garden;
	FGoldenHourSim Storm;
	/** Nullstilles for hvert slag. */
	TBitArray<> Struck;
	EHordeDamage GardenSource = EHordeDamage::Trail;
	float Clock = 0.f;
	/** Reach gjoer stormen bredere. */
	float AreaScale = 1.f;
	bool bLinked = false;
};
