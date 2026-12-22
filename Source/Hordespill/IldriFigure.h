#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "FigurHvile.h"
#include "IldriFigure.generated.h"

class UIldriAnim;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
struct FHordeCharacter;
struct FHordeHandMount;
struct FHordeWeapon;

/** Det spilleren sier fra om hver rute. */
struct FIldriFigureState
{
	FVector Velocity = FVector::ZeroVector;
	float FacingYaw = 0.f;
	float Speed01 = 0.f;
	float CastPose = 0.f;
	/** Sekunder siden forrige kast og til neste. NoCast naar det ikke er noe. */
	static constexpr float NoCast = 100.f;
	float TimeSinceCast = NoCast;
	float TimeToCast = NoCast;
	/** Naerkamp: hvilket sveip, sekundet i animasjonen, og grader fra kroppen til maalet. Negativt sveip = ingen ennaa. */
	int32 Sweep = -1;
	int32 SweepCount = 0;
	float SweepTime = 0.f;
	float SweepTwist = 0.f;
	float Flash = 0.f;
	float TimeSinceDeath = 0.f;
	/** 0..1, menyene slukker flammen. */
	float FlameLit = 1.f;
	/** Characters: spiller hennes egne bevegelser mellom rundene av Idle. */
	bool bLively = false;
	/** Stiller seg opp en gang og holder posituren. Uten klippet staar hun som ellers. */
	bool bReveal = false;
	bool bAlive = true;
};

/**
 * Figuren spilleren styrer. Modellen staar i UHordeRoster (Config/DefaultGame.ini). Mangler den, brukes en
 * midlertidig figur: Unreals mannequin (Verktoy/hent_figur.ps1) med malt drakt og myke flater til haar, ermer og baand.
 * AIldriPawn bruker bare Build, UpdateFigure, SnapFigure og GetMuzzle, saa spillet avhenger ikke av skjelettet.
 */
UCLASS()
class HORDESPILL_API UIldriFigure : public USceneComponent
{
	GENERATED_BODY()

public:
	/** false hvis mannequinen eller materialene mangler. Komponentens origo er mellom foettene. */
	bool Build(const FHordeCharacter& Character);
	/** Bytter vaapenet uten aa bygge figuren paa nytt. null tar det bort. Virker ogsaa uten en runde. */
	void SetWeapon(const FHordeWeapon* Choice);
	void UpdateFigure(const FIldriFigureState& State, float DeltaSeconds);
	/** Etter flytting eller ny runde: haar og baand starter i ro. */
	void SnapFigure();
	FVector GetMuzzle() const;
	/** Hoeyden haanden er i naa. */
	double GetHandHeight() const;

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
	bool BuildModel(const FHordeCharacter& Character);
	/** Finner haandflaten i hvilestillingen. */
	void SetUpHand(const FHordeHandMount& Mount);
	bool BuildMannequin();
	bool AddBody(class USkeletalMesh* Mesh);
	FTransform GetRest(FName Bone) const;
	void AddToBone(FSurface& Surface, FName Bone);
	void BuildHair();
	void BuildSleeves();
	void BuildFlame();
	void SetUpThrow(const FHordeCharacter& Character);
	void UpdateThrow(const FIldriFigureState& State, float DeltaSeconds);
	void UpdateSweep(const FIldriFigureState& State, float DeltaSeconds);
	static void AddStrand(FSurface& Surface, TConstArrayView<FVector> Centers, TConstArrayView<FVector2D> HalfSizes, const FVector& Side, const FLinearColor& Root, const FLinearColor& Tip, float Glow);
	static void OrientTriangles(FSurface& Surface, int32 FirstIndex);

	FVector RibbonAnchor(int32 Side) const;
	FVector TailAnchor() const;
	void StepCloth(float DeltaSeconds, const FVector& Velocity, bool bAlive);
	void DrawCloth();

	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY() TObjectPtr<UIldriAnim> Anim;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Cloth;
	/** Bare for Fire. */
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Flame;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Weapon;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;

	TArray<FPoint> Ribbons[2];
	TArray<FPoint> Tail;
	FName CharacterId;
	FName MountBone;
	/** Grepet i de felles aksene, i MountBone sitt rom. */
	FTransform Palm = FTransform::Identity;
	FTransform HeadRest = FTransform::Identity;
	FRotator Turn = FRotator::ZeroRotator;
	FName HandBone;
	float FlameLift = 5.f;
	float RunRate = 1.f;
	float FallRate = 1.f;
	float ThrowRelease = 0.f;
	/** Mannequinen har malt drakt og myke flater, en ferdig modell har alt selv. */
	int32 SweepCount = 0;
	bool bMannequin = false;
	bool bCanBlink = false;
	bool bClothDrawn = false;
	FFigurHvile Resting;
	/** Sekunder inn i Reveal. */
	double RevealTime = 0.0;
	TArray<double> ActLengths;
	float Yaw = 0.f;
	float StepRest = 0.f;
	float Clock = 0.f;
	float Flash = 0.f;
	bool bSnap = true;
};
