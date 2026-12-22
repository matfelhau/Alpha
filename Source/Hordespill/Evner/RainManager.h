#pragma once

#include "CoreMinimal.h"
#include "../HordeSim.h"
#include "../InstancePool.h"
#include "GameFramework/Actor.h"
#include "RainSim.h"
#include "RainManager.generated.h"

/** Drizzle, Stillwater og First Frost. Evnene utloeses av AAbilityManager. */
UCLASS()
class HORDESPILL_API ARainManager : public AActor
{
	GENERATED_BODY()

public:
	ARainManager();
	virtual void Tick(float DeltaSeconds) override;
	void ResetForRun();

	/** false naar ringen ikke er sluttet. */
	bool CloseRing();
	/** Staar hun der ringen kan sluttes? Regnes ut en gang i hvert bilde. */
	bool HasRing() const { return bRing; }
	/** false naar ingen er vaate. */
	bool Freeze(const FVector2f& Center);
	/** Er minst Count fiender vaate? Stopper saa snart den vet det. */
	bool HasSoaked(int32 Count) const;
	/** Regnet til en hjelper. */
	void PourHelper(const FVector2f& Center, EHordeDamage Source);

	const FStillwaterSettings& GetStillwater() const { return Puddles.GetStillwater(); }
	const FFirstFrostSettings& GetFrost() const { return Frost.GetSettings(); }

protected:
	virtual void BeginPlay() override;

private:
	struct FShower
	{
		FVector2f Center = FVector2f(0.f, 0.f);
		float Radius = 0.f;
		float Damage = 0.f;
		float Age = 0.f;
		EHordeDamage Source = EHordeDamage::Basic;
		bool bFallen = false;
	};
	struct FShard
	{
		FVector2f Position = FVector2f(0.f, 0.f);
		float Age = 0.f;
	};

	void HoldFrozen(FHordeSim& Sim) const;
	void DrawShowers();
	void DrawPuddles();
	void DrawLake();
	void DrawIce();

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BallMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;

	FInstancePool Balls;
	FInstancePool Cones;
	FDrizzleSettings Drizzle;
	FPuddleSim Puddles;
	FFrostSim Frost;
	TArray<FShower> Showers;
	TArray<FShard> Shards;
	/** Flatene innsjoeen tegnes med. Regnes ut naar den blir til. */
	TArray<FVector2f> Tiles;
	float TileSize = 0.f;
	/** Nullstilles for hvert slag. */
	TBitArray<> Struck;
	float Cooldown = 0.f;
	float SincePuddles = 0.f;
	float Clock = 0.f;
	bool bRing = false;
	bool bLinked = false;
};
