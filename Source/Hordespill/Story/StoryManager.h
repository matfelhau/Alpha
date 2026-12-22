#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StoryManager.generated.h"

class UInstancedStaticMeshComponent;

/** Tegner stedene i historien paa enga: ringen som fylles, traaden opp mot himmelen, og lyset der klokken ringer. Reglene er i FStorySim. */
UCLASS()
class HORDESPILL_API AStoryManager : public AActor
{
	GENERATED_BODY()

public:
	AStoryManager();
	void ResetForRun();
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	void DrawRing(const FVector2f& Center, float Radius, float Held, bool bInside);
	/** Up er 0 til 1: hvor mye av den nederste enden som er borte. */
	void DrawThread(const FVector2f& Foot, float Up);
	void DrawBell(const FVector2f& Place, float Fade);
	void Push(const FVector& Location, const FVector& Size, const FQuat& Rotation, const FLinearColor& Color, float Glow);
	void Flush();

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Mesh;
	TArray<FTransform> Transforms;
	TArray<float> Data;
	int32 Used = 0;
	int32 LastUsed = 0;
	/** Sekunder siden hvert sted ble klart. */
	TArray<float> Gone;
	float Clock = 0.f;
};
