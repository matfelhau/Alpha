#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HordeSim.h"
#include "HordeManager.generated.h"

class UInstancedStaticMeshComponent;

struct FHordeHit
{
	bool bHit = false;
	bool bKilled = false;
	FVector Location = FVector::ZeroVector;
};

/** Eier alle fiendene. Ingen actor per fiende: simulering i rene arrayer, tegning med instancing. */
UCLASS()
class HORDESPILL_API AHordeManager : public AActor
{
	GENERATED_BODY()

public:
	AHordeManager();

	// --- Laast grensesnitt, brukes av andre filer ---
	void ResetForRun();
	/** Naermeste levende fiende innen Range. false hvis ingen. */
	bool FindNearest(const FVector& From, float Range, FVector& OutLocation, FVector& OutVelocity) const;
	/** Foerste levende fiende som en kule med Radius treffer langs Start->End (XY). Gir skade og dytt. */
	FHordeHit HitAlongSegment(const FVector& Start, const FVector& End, float Radius, float Damage, float Knockback, EHordeEffect Effect = EHordeEffect::None);
	/** Alle levende som beroerer sirkelen og ikke er merket i Struck. Se FHordeSim::HitInCircle. */
	void HitInCircle(const FVector& Center, float Radius, float Damage, float Knockback, EHordeEffect Effect, TBitArray<>& Struck, TFunctionRef<void(const FHordeHit&)> OnHit);
	void HitInCircle(const FVector& Center, float Radius, float Damage, float Knockback, EHordeEffect Effect, TBitArray<>& Struck, FHordeSim::FReaches Reaches, TFunctionRef<void(const FHordeHit&)> OnHit);
	int32 GetAliveCount() const;
	int32 GetKillCount() const;
	/** For ytelsestest: hold bestanden paa Count (etterfyll straks). -1 = vanlig, voksende horde. */
	void SetFixedPopulation(int32 Count);

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	/** Slipper EXP for alle drap siden sist, uansett aarsak. */
	void HandleDeaths();
	/** Alle instansene av en kroppsdel. Fast antall per tegneplass. */
	struct FPart
	{
		UInstancedStaticMeshComponent* Mesh = nullptr;
		int32 PerSlot = 1;
		TArray<FTransform> Now;
		TArray<FTransform> Before;
	};

	/** Utseendet til en fiende denne ruten. */
	struct FPose
	{
		FVector2f Position;
		FVector2f Facing;
		float Radius;
		float Phase;
		float Grow;
		float Squash;
		float Lift;
	};

	UInstancedStaticMeshComponent* MakePart(const TCHAR* Name, int32 PartIndex, int32 PerSlot, bool bShadow);
	void SetUpPart(FPart& Part, const TCHAR* MeshPath, const FLinearColor& ColorA, const FLinearColor& ColorB, float Glow);
	void Draw();
	void WriteSlot(int32 Slot, const FPose& Pose);
	void SetFlash(int32 Slot, float Flash);

	static constexpr int32 NumParts = 3;

	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Body;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Horns;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Eyes;

	FPart Parts[NumParts];
	/** Synlig forrige rute / denne ruten, per tegneplass. */
	TArray<uint8> WasVisible;
	TArray<uint8> IsVisible;
	/** Sist opplastede treffblink per plass, saa custom data bare sendes ved endring. */
	TArray<uint8> SentFlash;
	int32 LastUsedSlots = 0;

	FHordeSim Sim;
	FVector2f PlayerPosition = FVector2f(0.f, 0.f);
	int32 FixedPopulation = -1;
	int32 RunSeed = 1;
	bool bHasTickPrerequisite = false;
};
