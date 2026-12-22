#pragma once

#include "CoreMinimal.h"
#include "../HordeSim.h"
#include "../InstancePool.h"
#include "BlazeSim.h"
#include "GameFramework/Actor.h"
#include "BlazeManager.generated.h"

/** Wildfire Dash og Flashpoint, evnene til Ronja (id tamsin). Utloeses av AAbilityManager. AIldriPawn flytter henne i rushet. */
UCLASS()
class HORDESPILL_API ABlazeManager : public AActor
{
	GENERATED_BODY()

public:
	ABlazeManager();
	virtual void Tick(float DeltaSeconds) override;
	void ResetForRun();

	void Dash();
	/** false naar ingen brenner. */
	bool Ignite(const FVector2f& Center, EHordeDamage Source = EHordeDamage::Burst);
	/** Brenner minst Count fiender? Stopper saa snart den vet det. */
	bool HasBurning(int32 Count) const;

	const FDashSettings& GetDash() const { return DashSettings; }
	const FFlashpointSettings& GetFlashpoint() const { return Flashpoint.GetSettings(); }

protected:
	virtual void BeginPlay() override;

private:
	/** En flamme langs rushet, eller en eksplosjon. Skaden er gjort. */
	struct FLook
	{
		FVector2f Center = FVector2f(0.f, 0.f);
		float Radius = 0.f;
		float Age = 0.f;
	};

	void DrawFlames();
	void DrawBlasts();

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BallMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;

	FInstancePool Balls;
	FInstancePool Cones;
	FDashSettings DashSettings;
	FFlashpointSim Flashpoint;
	EHordeDamage BlastSource = EHordeDamage::Burst;
	TArray<FVector2f> Burning;
	TArray<FLook> Flames;
	TArray<FLook> Blasts;
	/** Hver fiende tar skade en gang per rush. */
	TBitArray<> Passed;
	FVector2f LastPlace = FVector2f(0.f, 0.f);
	float Clock = 0.f;
	bool bDashing = false;
	bool bLinked = false;
};
