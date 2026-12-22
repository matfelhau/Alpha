#pragma once

#include "CoreMinimal.h"
#include "ElementEffects.h"
#include "GameFramework/Actor.h"
#include "InstancePool.h"
#include "MeadowSim.h"
#include "MeadowManager.generated.h"

class AHordeManager;
class UInstancedStaticMeshComponent;
class UTexture2D;

/**
 * Living Meadow: gresset svarer paa elementet i angrepene. Foerst bare Fire.
 * Gresset og bakken leser ilden fra en liten tekstur, saa ingen gresstuer flyttes herfra. Blomstene krymper sammen med det.
 */
UCLASS()
class HORDESPILL_API AMeadowManager : public AActor
{
	GENERATED_BODY()

public:
	/** Hvor langt ilden sprer seg fra hvert slags angrep, i ruter. */
	static constexpr int32 HitHeat = 1;
	static constexpr int32 AbilityHeat = 2;

	AMeadowManager();
	virtual void Tick(float DeltaSeconds) override;
	/** Menyene viser engen uten brannflekker. */
	virtual void SetActorHiddenInGame(bool bNewHidden) override;

	void ResetForRun();
	/** Et angrep traff her. Elementer som gresset ikke svarer paa ennaa, gjoer ingenting. */
	void Strike(const FVector2f& Center, float Radius, EHordeEffect Effect, int32 Heat);
	const FMeadowSim& GetSim() const { return Sim; }

protected:
	virtual void BeginPlay() override;

private:
	/** Fiender som staar i ilden, faar Burning. */
	void BurnEnemies(AHordeManager& Horde) const;
	/** Varslene fra fiendene skal synes over ilden. Leses en gang per rute. */
	void FindWarnings(const AHordeManager& Horde);
	/** Hvor mye ilden her skal synes, 0..1. Lav der en Lancer sikter, og dempet under bosskamper. */
	float GetShown(const FVector2f& Position) const;
	void DrawFlames(const FVector2f& Player);
	/** Sender rutene til materialene og blomstene. Roed er brent gress, groenn er gloed. */
	void SendTexture();

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;
	UPROPERTY() TObjectPtr<UTexture2D> Texture;

	/** Strekket en fiende sikter langs. */
	struct FLane
	{
		FVector2f Start = FVector2f(0.f, 0.f);
		FVector2f Way = FVector2f(0.f, 0.f);
	};
	TArray<FLane> Lanes;
	float Calm = 1.f;

	FInstancePool Cones;
	FMeadowSim Sim;
	float Clock = 0.f;
	float BurnClock = 0.f;
	float TextureClock = 0.f;
	int32 RunSeed = 1;
	/** Uten landskapet er det ikke noe gress. */
	bool bHasGrass = false;
	bool bLinked = false;
	bool bTextureDirty = true;
};
