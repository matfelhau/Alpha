#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ReapSim.h"
#include "ReapManager.generated.h"

class AIldriPawn;
class UInstancedStaticMeshComponent;

/** Reap, grunnangrepet til Juniper: et bredt ljaasveip. Fiender det dreper, blir blomster. */
UCLASS()
class HORDESPILL_API AReapManager : public AActor
{
	GENERATED_BODY()

public:
	AReapManager();
	void ResetForRun();
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	UInstancedStaticMeshComponent* MakeParts(const TCHAR* Name);
	void DrawSwing(const FVector& Center);
	void DrawFlowers();

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Blade;
	/** Kronblader og midten, fast antall per blomst. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Petals;

	FReapSim Sim;
	TArray<FTransform> PetalTransforms;
	TArray<float> PetalData;
	int32 LastPetals = 0;
	bool bBladeHidden = true;
	bool bLinked = false;
};
