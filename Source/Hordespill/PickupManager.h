#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InstancePool.h"
#include "KrystallForm.h"
#include "PickupSim.h"
#include "PickupManager.generated.h"

class UInstancedStaticMeshComponent;

/** Tegner det som ligger paa bakken, og holder EXP og nivaa for runden. */
UCLASS()
class HORDESPILL_API APickupManager : public AActor
{
	GENERATED_BODY()

public:
	APickupManager();

	void ResetForRun();
	void Drop(EPickupType Type, const FVector& Location, int32 Value = 1);
	/** Som Drop, men store verdier blir flere biter. */
	void DropSplit(EPickupType Type, const FVector& Location, int32 Value, float Spread);

	/** En fiende doede her, og kan slippe en Lodestone. */
	void OfferLodestone(const FVector& Location);
	/** Plassen til den som ligger paa bakken. */
	bool GetLodestone(FVector2f& OutPlace) const;

	/** Suger inn all EXP som ligger paa bakken. Kortene for nivaaene venter til alt er framme. */
	void PullAll();
	/** Ogsaa i ruten der det siste kommer fram. */
	bool IsPullingAll() const { return bPulling; }

	/** Nivaaet runden starter paa, til Training Ground. Gir ingen kort. */
	void SetLevel(int32 Level) { Progress.Reset(Level); }
	const FExpProgress& GetProgress() const { return Progress; }
	int32 GetCount() const { return Sim.Num(); }
	/** Sekunder siden forrige nivaa, stort tall hvis ingen. */
	float GetTimeSinceLevelUp() const { return LevelUpAge; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	void Draw();
	void DrawExp(const FPickup& Item, const FVector2f& Player);
	void DrawLodestone(const FPickup& Item);
	void DrawLevelUp();
	void SetUp(UInstancedStaticMeshComponent* Mesh, const TCHAR* MeshPath, int32 Count);

	/** En per form, se KrystallForm. */
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> CrystalMeshes;
	/** Halene naar alt suges inn, og Lodestone. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;
	/** Ringen naar hun gaar opp i nivaa. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Ring;

	FPickupSim Sim;
	FLodestoneDrop Lodestones;
	FExpProgress Progress;
	TArray<FPickup> Collected;
	FInstancePool Crystals[KrystallForm::NumTiers];
	FInstancePool Cones;
	/** Nivaaer fra PullAll som ikke har gitt kort ennaa. */
	int32 WaitingLevels = 0;
	bool bPulling = false;
	/** Saa lenge til kortene kan komme. Tallet skal rekke aa telle ferdig. */
	float LevelWait = 0.f;
	float Clock = 0.f;
	float LevelUpAge = 1000.f;
	bool bRingHidden = true;
	bool bLinked = false;
	/** -HordeExp=800 holder saa mange biter paa bakken, i alle tre formene, for ytelsestest og bilder. */
	int32 FixedCount = 0;
	/** -HordeDrag=5 suger inn alt etter saa mange sekunder, til bilder. */
	float PullAt = -1.f;
	/** -HordeLodestone=5 lar den foerste fienden som doer etter saa mange sekunder, slippe en. */
	float LodestoneAt = -1.f;
};
