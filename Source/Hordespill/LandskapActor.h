#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LandskapActor.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;
class UProceduralMeshComponent;

/** Formen paa bakken og stien. Ren matematikk, saa gress, traer og bakke er enige. */
namespace Landskap
{
	/** 0 inne paa slagfeltet, stiger til aaser utenfor. */
	HORDESPILL_API float Height(float X, float Y);
	/** 0 = gress, 1 = midt paa stien. Samme formel som i Verktoy/lag_innhold.py (BAKKE_KODE). */
	HORDESPILL_API float Path(float X, float Y);
}

/** Lysning i skogen: gress i vinden, traer, steiner, sol og himmel. Trenger skogpakken fra StyleHex, som ligger utenfor git. */
UCLASS()
class HORDESPILL_API ALandskapActor : public AActor
{
	GENERATED_BODY()

public:
	ALandskapActor();
	/** false uten skogpakken. Da brukes AArenaActor. */
	static bool IsAvailable();
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	UInstancedStaticMeshComponent* AddModel(const TCHAR* Path, bool bShadow, float CullDistance);
	void BuildGround();
	void BuildGrass();
	void BuildFlowers();
	void BuildEdge();
	void BuildForest();
	/** Figurer, fiender og effekter tegnes i custom depth, saa PP_Toon vet hvem som skal ha tegneseriestil. */
	void MarkToonActors();

	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Ground;
	UPROPERTY() TObjectPtr<UPostProcessComponent> PostProcess;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> GrassPaint;
	float MarkTime = 0.f;
};
