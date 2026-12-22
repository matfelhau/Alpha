#pragma once

#include "CoreMinimal.h"
#include "ChordSim.h"
#include "GameFramework/Actor.h"
#include "ChordManager.generated.h"

class UInstancedStaticMeshComponent;

/** Power Chord, grunnangrepet til Lyric: en lydring fra kroppen hennes paa hvert slag i takten. */
UCLASS()
class HORDESPILL_API AChordManager : public AActor
{
	GENERATED_BODY()

public:
	AChordManager();
	void ResetForRun();
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	void Draw();

	/** Lydboelgen: staver i ring, som en equalizer. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Bars;

	FChordSim Sim;
	FChordRhythm Rhythm;
	TArray<FTransform> Transforms;
	TArray<float> Data;
	int32 LastDrawn = 0;
	bool bLinked = false;
};
