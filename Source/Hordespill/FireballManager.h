#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FireballSim.h"
#include "Evner/FormPool.h"
#include "FireballManager.generated.h"

class AHordeManager;
class AIldriPawn;
class UInstancedStaticMeshComponent;
class UPointLightComponent;

/** Automatiske ildkuler mot naermeste fiende, pluss gnister og annen treffrespons. */
UCLASS()
class HORDESPILL_API AFireballManager : public AActor
{
	GENERATED_BODY()

public:
	AFireballManager();
	virtual void Tick(float DeltaSeconds) override;

	// --- Laast grensesnitt, brukes av andre filer ---
	void ResetForRun();

protected:
	virtual void BeginPlay() override;

private:
	void LinkTickOrder(AIldriPawn* Ildri, AHordeManager* Horde);
	void TryShoot(float DeltaSeconds, float AttackSpeed, AIldriPawn& Ildri, const AHordeManager& Horde);
	void UpdateLight(float DeltaSeconds, const FFireballStepResult& Result);

	void DrawAll();
	void DrawBalls(const FVector& CameraLocation);
	void DrawPuffs(const FVector& CameraLocation);
	void DrawSparks();
	/** Diameter i cm langs lokale akser. */
	void PushBlob(const FVector& Location, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float Glow, float Blink = 0.f);
	void PushBall(const FVector& Location, float Radius, const FLinearColor& Color, float Glow, float Blink = 0.f);

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Blobs;
	/** Kometen, ett bilde i hver. */
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> CometMeshes;
	/** Ett samlet lys for alle kulene. */
	UPROPERTY() TObjectPtr<UPointLightComponent> FireLight;

	TWeakObjectPtr<AIldriPawn> LinkedIldri;
	TWeakObjectPtr<AHordeManager> LinkedHorde;

	FFireballSim Sim;

	TArray<FFormPool> Comets;
	TArray<FTransform> BlobTransforms;
	TArray<float> BlobData;
	int32 UsedBlobs = 0;
	int32 LastUsedBlobs = 0;

	float LightLevel = 0.f;
	float LightPulse = 0.f;
	/** Oppgraderinger gjoer kulene stoerre. */
	float SizeFactor = 1.f;
};
