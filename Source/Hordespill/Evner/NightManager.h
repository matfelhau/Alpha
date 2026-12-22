#pragma once

#include "CoreMinimal.h"
#include "../HordeSim.h"
#include "../InstancePool.h"
#include "GameFramework/Actor.h"
#include "NightSim.h"
#include "NightManager.generated.h"

/** Nightfall, Borrowed Time og Midnight. Evnene utloeses av AAbilityManager. */
UCLASS()
class HORDESPILL_API ANightManager : public AActor
{
	GENERATED_BODY()

public:
	ANightManager();
	virtual void Tick(float DeltaSeconds) override;
	void ResetForRun();

	void BeginSaving() { Borrow.Begin(); }
	bool IsSaving() const { return Borrow.IsSaving(); }
	/** Skaden som venter paa Midnight. */
	float GetSaved() const { return Borrow.GetTotal(); }
	/** Alt som er spart, treffer. */
	void Strike();
	/** Viften til en hjelper. */
	void SpreadHelper(const FVector2f& Center, EHordeDamage Source);

	const FBorrowSettings& GetSettings() const { return Borrow.GetSettings(); }

protected:
	virtual void BeginPlay() override;

private:
	struct FMark
	{
		FVector2f Position = FVector2f(0.f, 0.f);
		float Age = 0.f;
	};

	/** Sparer Damage til alle som ble merket i Struck siden Before. */
	void Save(const FHordeSim& Sim, const TBitArray<>& Struck, const TBitArray<>& Before, float Damage);
	void DrawFans();
	void DrawSaving(const FHordeSim& Sim, const FVector2f& Player);
	void DrawMarks();

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BallMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ConeMesh;

	FInstancePool Balls;
	FInstancePool Cones;
	FNightfallSim Night;
	FBorrowSim Borrow;
	EHordeDamage HelperSource = EHordeDamage::AssistOne;
	TArray<FMark> Marks;
	float Clock = 0.f;
	bool bLinked = false;
};
