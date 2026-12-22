#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SlashSim.h"
#include "Weapons/WaveSim.h"
#include "SlashManager.generated.h"

class AIldriPawn;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;

/** Radiant Arc, armsveipet til Aurora, og Reap, det store sveipet til Juniper. Treffer alt i buen foran henne. */
UCLASS()
class HORDESPILL_API ASlashManager : public AActor
{
	GENERATED_BODY()

public:
	ASlashManager();
	void ResetForRun();
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	/** Tallene for den valgte figuren, elementet, kortene og vaapenet. false naar hun ikke sveiper. */
	bool GetSettings(const AIldriPawn& Ildri, FSlashSettings& Out) const;
	void Draw(const AIldriPawn* Ildri);
	void DrawWaves(const AIldriPawn* Ildri);
	/** Loev og blomsterblader som foelger haanden i Reap. */
	void DrawPetals(const FVector& Base, bool bShow);

	/** Lysbuen etter haanden. */
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Trail;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Paint;
	/** Boelgene First Light sender ut. */
	UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> WaveMeshes;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> WavePaints;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Petals;

	FSlashSim Sim;
	/** Med Daybreak sender hvert sveip en boelge, saa flere kan vaere ute samtidig. */
	static constexpr int32 MaxWaves = 3;
	FWaveSim Waves[MaxWaves];
	int32 NextWave = 0;
	FLinearColor Color = FLinearColor::White;
	/** Dette sveipet har fargen til element nummer to. */
	bool bSecondColor = false;
	/** Sveipet som gaar, skal sende ut en boelge naar det treffer. */
	bool bWaveNext = false;
	bool bWaveAround = false;
	/** Faktor paa skaden i den neste boelgen. */
	float WaveDamage = 1.f;
	bool bPetals = false;
	bool bPetalsShown = false;
	bool bLinked = false;
};
