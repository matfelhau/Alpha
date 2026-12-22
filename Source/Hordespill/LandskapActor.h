#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Home/MenuScene.h"
#include "Templates/Function.h"
#include "LandskapActor.generated.h"

class UDirectionalLightComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPostProcessComponent;
class UProceduralMeshComponent;
class UExponentialHeightFogComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UStaticMesh;
class UTexture;

/** Formen paa bakken og stien. Ren matematikk, saa gress, traer og bakke er enige. */
namespace Landskap
{
	/** 0 inne paa slagfeltet, stiger til aaser utenfor. */
	HORDESPILL_API float Height(float X, float Y);
	/** Avstand fra midten av stien, med en ujevn kant ved 158. Samme formel som StiAvstand i Verktoy/lag_innhold.py. */
	HORDESPILL_API float PathDistance(float X, float Y);
	/** 0 = gress, 1 = paa stien. */
	HORDESPILL_API float Path(float X, float Y);

	/** En stein ved stien. Bare til aa se paa, alle gaar rett gjennom. */
	struct FPathStone
	{
		FVector2f Place = FVector2f(0.f, 0.f);
		/** 0 til 2, slik modellene er nummerert. */
		int32 Kind = 0;
		float Scale = 1.f;
		/** Smaa steiner ligger paa selve stien. De store staar i gresset ved siden av. */
		bool bPebble = false;
	};
	/** De samme hver gang, og aldri foran figuren i menyen. */
	HORDESPILL_API TArray<FPathStone> GetPathStones();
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
	/** En modell fra skogpakken, med stien under Meshes. null uten pakken. */
	static UStaticMesh* LoadModel(const TCHAR* Path);
	/** Aktoerer med denne er natur, og tegnes som landskapet og ikke som figurene. */
	static const FName NatureTag;
	/** 1 = lys himmel bak menyene, der kameraet ser mot horisonten. 0 = som i runden. */
	void SetMenuSky(float Amount);
	/** Lyset bak menyene. Virker like mye som SetMenuSky, saa runden alltid er om dagen. */
	void SetMenuScene(const FSceneLight& Light);
	/** Brannen i gresset, se AMeadowManager. Gresset og bakken leser samme tekstur. */
	void SetMeadowTexture(UTexture* Burn);
	/** Krymper blomstene der gresset er brent. Burnt er 0..1 for et sted. Bare de som endrer seg, sendes videre. */
	void UpdateFlowers(TFunctionRef<float(const FVector2f& Position)> Burnt);

protected:
	virtual void BeginPlay() override;

private:
	UInstancedStaticMeshComponent* AddModel(const TCHAR* Path, bool bShadow, float CullDistance, bool bTree = true);
	void UpdateSky();
	void BuildGround();
	void BuildGrass();
	void BuildFlowers();
	void BuildPathStones();
	void BuildEdge();
	void BuildForest();
	/** Blomstene av ett slag, saa de kan krympe og vokse fram igjen. */
	struct FFlowerKind
	{
		UInstancedStaticMeshComponent* Mesh = nullptr;
		/** Full stoerrelse. */
		TArray<FTransform> Full;
		TArray<FTransform> Now;
		/** Trinnet hver blomst vises med, 0 = hel. */
		TArray<uint8> Step;
	};
	TArray<FFlowerKind> Flowers;

	/** Figurer, fiender og effekter tegnes i custom depth, saa PP_Toon vet hvem som skal ha tegneseriestil. */
	void MarkToonActors();

	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Ground;
	UPROPERTY() TObjectPtr<UPostProcessComponent> PostProcess;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> GrassPaint;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> GroundPaint;
	UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Sky;
	UPROPERTY() TObjectPtr<USkyLightComponent> Ambient;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
	float MarkTime = 0.f;
	float MenuSky = 0.f;
	FSceneLight MenuLight;
};
