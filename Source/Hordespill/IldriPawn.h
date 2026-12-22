#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Evner/BlazeSim.h"
#include "HordeRoster.h"
#include "Meny/RundeTreff.h"
#include "IldriPawn.generated.h"

class UCameraComponent;
class UCapsuleComponent;
class UIldriFigure;
class UInputAction;
class UInputMappingContext;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMesh;
struct FHordeCharacter;

/** Spilleren: WASD, kamera skraatt ovenfra, plassholderfigur, liv. */
UCLASS()
class HORDESPILL_API AIldriPawn : public APawn
{
	GENERATED_BODY()

public:
	AIldriPawn();

	// --- Laast grensesnitt, brukes av andre filer ---
	void ResetForRun();
	/** Ett fiendetreff. Usaarbarhetstid etter treff haandteres her. Returnerer true hvis skaden telte. */
	bool TakeHit(float Damage, const FVector& From, EHordeKind Kind = EHordeKind::Count, bool bShot = false);
	/** De siste treffene i runden. */
	const FRundeTreffLogg& GetHits() const { return Hits; }
	bool IsAlive() const { return Health > 0.f; }
	float GetHealth() const { return Health; }
	float GetMaxHealth() const;
	/** Fyller paa liv, aldri over fullt og aldri etter doeden. Gjoer ingenting i Boss Rush. */
	void Heal(float Amount);
	/** Flytter kameraet uten aa gli, ogsaa mens runden staar stille. */
	void SnapCamera() { TickCamera(0.f, true); }
	/** Elementet i denne runden. Et bytte i menyen gjelder fra neste. */
	EHordeElement GetElement() const { return Element; }
	/** Haandflaten, der ildkulene starter. */
	FVector GetMuzzleLocation() const;
	/** Kalles naar en ildkule skytes, retning i XY. */
	void NotifyCast(const FVector& Direction);
	/** Alle kast og sveip til naa. Lydene ser paa den. */
	uint32 GetCastCount() const { return CastCount; }
	/** Sveiper med armen. Step er plassen i figurens Sweeps, Rate farten paa animasjonen. */
	void NotifySweep(const FVector& Direction, int32 Step, float Rate);
	/** Verdenshoeyden buen skal ligge i, der haanden er. */
	double GetSweepHeight() const;
	/** Hvor lenge til neste kast, saa armen kan lades opp i tide. */
	void SetTimeToCast(float Seconds) { TimeToCast = Seconds; }
	/** Rusher i loeperetningen, eller dit hun ser naar hun staar. Ingenting skader henne underveis. */
	void Dash(float Distance, float Time);
	bool IsDashing() const { return DashMove.IsRunning(); }
	/** Kort kameraristing, Strength 0..1. */
	void AddCameraKick(float Strength);
	/** Flytter kameraet inn mot et sted paa bakken. Amount 0 er vanlig, 1 er helt inne. Settes hver rute. */
	void SetCloseUp(const FVector2f& Place, float Amount) { CloseUpPlace = Place; CloseUp = Amount; }
	/** For autotest: styrer bevegelse uten tastatur. */
	void SetAutopilot(bool bEnabled) { bAutopilot = bEnabled; }
	bool IsAutopilot() const { return bAutopilot; }
	void SetInvulnerable(bool bEnabled) { bInvulnerable = bEnabled; }
	/** Flammen er tegnet for spillkameraet, saa den tennes foerst paa vei inn i runden. */
	void SetFlameWanted(bool bWanted) { bFlameWanted = bWanted; }
	/** Egne bevegelser i stedet for bare Idle, til Characters. */
	void SetLively(bool bWanted) { bLively = bWanted; }
	/** Figuren som vises naa. */
	FName GetShownId() const { return ShownId; }

	/** Bytter figuren som vises. bSimple tvinger fram den enkle reservefiguren, som ellers bare brukes naar modellene mangler. */
	void ShowCharacter(const FHordeCharacter& Character, bool bSimple);
	bool IsShowingSimple() const { return FigureRoot != nullptr; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
	virtual void BeginPlay() override;

private:
	/** Knytter tastene fra Settings til handlingene. Kalles paa nytt naar de byttes. */
	void MapKeys();
	void OnRestartPressed();
	void OnConfirmPressed();
	void OnQuitPressed();
	void OnTrainingPressed();
	/** Se AAbilityManager. */
	void OnAbilityPressed(int32 Slot);
	/** Se ATeamManager. */
	void OnHelperPressed(int32 Helper);
	void TryRestartAfterDeath();

	FVector ReadMoveInput() const;
	FVector AutopilotInput(float DeltaSeconds);
	void TickMovement(float DeltaSeconds);
	void TickFacing(float DeltaSeconds);
	void TickFigure(float DeltaSeconds);
	void TickPaint();
	float GetHitFlash() const;
	void TickCamera(float DeltaSeconds, bool bSnap);

	/** Bygger figuren paa nytt hvis en annen er valgt. */
	void ShowSelected();
	/** Et nytt valg i menyen vises med en gang. */
	void ShowChoice();
	void ClearFigure();
	void BuildFigure();
	USceneComponent* AddPivot(USceneComponent* Parent, const FVector& Offset);
	/** Size er ferdig stoerrelse i cm. Paint er indeks i Paints. */
	void AddPart(USceneComponent* Parent, UStaticMesh* Mesh, int32 Paint, const FVector& Offset, const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator);

	UPROPERTY() TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;

	UPROPERTY() TObjectPtr<UInputMappingContext> InputMapping;
	UPROPERTY() TObjectPtr<UInputAction> MoveAction;
	UPROPERTY() TObjectPtr<UInputAction> RestartAction;
	UPROPERTY() TObjectPtr<UInputAction> ConfirmAction;
	UPROPERTY() TObjectPtr<UInputAction> QuitAction;
	/** Endrer oppsettet paa Training Ground. */
	UPROPERTY() TObjectPtr<UInputAction> TrainingAction;
	UPROPERTY() TArray<TObjectPtr<UInputAction>> AbilityActions;
	UPROPERTY() TArray<TObjectPtr<UInputAction>> HelperActions;

	/** Null hvis mannequinen mangler; da brukes den enkle figuren under. */
	UPROPERTY() TObjectPtr<UIldriFigure> Figure;
	bool bFlameWanted = true;
	bool bLively = false;
	float FlameLit = 1.f;

	// Ledd i den enkle reservefiguren.
	UPROPERTY() TObjectPtr<USceneComponent> FigureRoot;
	UPROPERTY() TObjectPtr<USceneComponent> BodyPivot;
	UPROPERTY() TObjectPtr<USceneComponent> HeadPivot;
	UPROPERTY() TObjectPtr<USceneComponent> LeftLeg;
	UPROPERTY() TObjectPtr<USceneComponent> RightLeg;
	UPROPERTY() TObjectPtr<USceneComponent> LeftArm;
	UPROPERTY() TObjectPtr<USceneComponent> RightArm;
	UPROPERTY() TObjectPtr<USceneComponent> FlamePivot;
	UPROPERTY() TObjectPtr<USceneComponent> LanternPivot;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> TailPivots;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> CapePivots;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;

	FName ShownId;
	EHordeElement Element = EHordeElement::Fire;
	float Health = 100.f;
	FRundeTreffLogg Hits;
	bool bAutopilot = false;
	bool bInvulnerable = false;

	FVector MoveVelocity = FVector::ZeroVector;
	FVector AutoDirection = FVector::ZeroVector;
	float FacingYaw = 0.f;
	float CastYaw = 0.f;
	float CastFacingTime = 0.f;
	float HitProtection = 0.f;
	FDashSim DashMove;
	float TimeSinceDeath = 0.f;

	// Animasjon.
	float AnimTime = 0.f;
	float StridePhase = 0.f;
	float CastPose = 0.f;
	float TimeSinceCast = 100.f;
	float TimeToCast = 100.f;
	int32 Sweep = -1;
	int32 SweepCount = 0;
	uint32 CastCount = 0;
	float SweepTime = 0.f;
	float SweepRate = 1.f;
	float NearCamera = 0.f;
	float NearPitch = 0.f;
	float NearYaw = 0.f;
	float LanternHeat = 0.f;
	float PaintFlash = 0.f;
	float Drag = 0.f;
	float DragRate = 0.f;
	float Swing = 0.f;
	float SwingRate = 0.f;

	// Kamera.
	FVector CameraFocus = FVector::ZeroVector;
	FVector2f CloseUpPlace = FVector2f(0.f, 0.f);
	float CloseUp = 0.f;
	float ShakeLevel = 0.f;
	float ShakeTime = 0.f;
};
