#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Home/MenuScene.h"
#include "LandskapActor.generated.h"

class UDirectionalLightComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;
class UProceduralMeshComponent;
class UExponentialHeightFogComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;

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
	/** 1 = lys himmel bak menyene, der kameraet ser mot horisonten. 0 = som i runden. */
	void SetMenuSky(float Amount);
	/** Lyset bak menyene. Virker like mye som SetMenuSky, saa runden alltid er om dagen. */
	void SetMenuScene(const FSceneLight& Light);

protected:
	virtual void BeginPlay() override;

private:
	UInstancedStaticMeshComponent* AddModel(const TCHAR* Path, bool bShadow, float CullDistance);
	void UpdateSky();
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
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Sky;
	UPROPERTY() TObjectPtr<USkyLightComponent> Ambient;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
	float MarkTime = 0.f;
	float MenuSky = 0.f;
	FSceneLight MenuLight;
};
