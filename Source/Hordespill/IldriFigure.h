#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "IldriFigure.generated.h"

class UIldriAnim;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USkeletalMeshComponent;

/** Det spilleren sier fra om hver rute. */
struct FIldriFigureState
{
	FVector Velocity = FVector::ZeroVector;
	float FacingYaw = 0.f;
	float Speed01 = 0.f;
	float CastPose = 0.f;
	float Flash = 0.f;
	float TimeSinceDeath = 0.f;
	bool bAlive = true;
};

/**
 * Menneskelig, midlertidig Ildri: Unreals mannequin (hentes med Verktoy/hent_figur.ps1) med malt drakt,
 * og haar, hestehale og kappe som egne, myke flater. Byttes ut naar den ferdige modellen kommer:
 * AIldriPawn bruker bare Build, UpdateFigure, SnapFigure og GetMuzzle.
 */
UCLASS()
class HORDESPILL_API UIldriFigure : public USceneComponent
{
	GENERATED_BODY()

public:
	/** false hvis mannequinen eller materialene mangler. Komponentens origo er mellom foettene. */
	bool Build();
	void UpdateFigure(const FIldriFigureState& State, float DeltaSeconds);
	/** Etter flytting eller ny runde: haar og kappe starter i ro. */
	void SnapFigure();
	FVector GetMuzzle() const;

private:
	struct FPoint
	{
		FVector Now = FVector::ZeroVector;
		FVector Before = FVector::ZeroVector;
	};

	struct FSurface
	{
		TArray<FVector> Vertices;
		TArray<FVector> Normals;
		TArray<FColor> Colors;
		TArray<int32> Triangles;
	};

	UProceduralMeshComponent* AddMesh(USceneComponent* Parent, bool bWorldSpace);
	void BuildHair();
	void BuildFlame();
	static void AddStrand(FSurface& Surface, TConstArrayView<FVector> Centers, TConstArrayView<FVector2D> HalfSizes, const FVector& Side, const FLinearColor& Root, const FLinearColor& Tip, float Glow);
	static void OrientTriangles(FSurface& Surface, int32 FirstIndex);

	FVector CapeAnchor(int32 Column) const;
	FVector TailAnchor() const;
	void StepCloth(float DeltaSeconds, const FVector& Velocity, bool bAlive);
	void DrawCloth();

	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY() TObjectPtr<UIldriAnim> Anim;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Hair;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Cloth;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Flame;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;

	TArray<FPoint> Cape;
	TArray<FPoint> Tail;
	FSurface CapeSurface;
	FSurface TailSurface;
	FTransform HeadRest = FTransform::Identity;
	float Yaw = 0.f;
	float StepRest = 0.f;
	float Clock = 0.f;
	float Flash = 0.f;
	bool bSnap = true;
};
