#pragma once

#include "CoreMinimal.h"
#include "../InstancePool.h"
#include "GameFramework/Actor.h"
#include "SpecialCards.h"
#include "BossCardManager.generated.h"

/** Last Toll og Lantern Dust, kortene fra bossene. Lages av UHordeUpgrades naar spilleren tar det foerste av dem. */
UCLASS()
class HORDESPILL_API ABossCardManager : public AActor
{
	GENERATED_BODY()

public:
	ABossCardManager();
	virtual void Tick(float DeltaSeconds) override;
	void ResetForRun() { Sim.Reset(); }

protected:
	virtual void BeginPlay() override;

private:
	void DrawToll(const FVector& Center);
	void DrawDust(const FVector& Center);

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BallMesh;

	FInstancePool Balls;
	FBossCardSim Sim;
	/** De som er truffet av ringen som gaar. */
	TBitArray<> Rung;
	TBitArray<> Dusted;
	FVector TollCenter = FVector::ZeroVector;
	float Clock = 0.f;
	bool bLinked = false;
};
