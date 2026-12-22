#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MenyFlyt.h"
#include "MenyActor.generated.h"

class AHordeGameMode;
class SMenyRot;
class UCameraComponent;
class UIldriFigure;
class UStaticMeshComponent;

/**
 * Menyene fra spillet aapnes til runden starter, og pause og resultat etterpaa.
 * Bakgrunnen er selve spillverdenen: figuren staar paa slagfeltet, og kameraet reiser opp til spillkameraet naar runden starter.
 */
UCLASS()
class HORDESPILL_API AMenyActor : public AActor
{
	GENERATED_BODY()

public:
	AMenyActor();
	/** Automatiske kjoeringer gaar rett inn i runden. -HordeUtenMeny gjoer det samme. */
	static bool IsWanted();
	/** -MenyBilder tar skjermbilde av hver skjerm i Saved/Skjermbilder og avslutter. */
	static bool IsPhotographing();

	virtual void Tick(float DeltaSeconds) override;

	const FMenyFlyt& GetFlow() const { return Flow; }
	/** Tittel, hovedmeny, figurer eller paa vei inn: runden staar stille. */
	bool IsBeforeRun() const;
	bool IsPaused() const { return Flow.GetSide() == EMenyside::Paused; }
	/** Sekunder paa denne skjermen. */
	float GetSideTime() const { return SideTime; }
	/** 0..1, svart over alt. */
	float GetCurtain() const;
	int32 GetShownFigure() const { return ShownFigure; }
	bool IsSelected(int32 Index) const;
	/** Tallene paa resultatskjermen. */
	float GetRunTime() const;
	int32 GetKills() const;
	int32 GetLevel() const;

	// Fra tastatur, mus og kontroller.
	void Move(int32 Step);
	void Mark(int32 Index) { Flow.Mark(Index); }
	void Confirm();
	void Choose(EMenyvalg Choice);
	void Back();
	void ShowFigure(int32 Index);
	void SelectShownFigure();
	void MoveTab(int32 Step) { Flow.MoveTab(Step); }
	void ShowTab(EMenyfane Tab) { Flow.ShowTab(Tab); }
	/** Neste element paa Overview og neste vaapen paa Weapon. */
	void MoveOption(int32 Step);
	/** Hvor mange det er aa velge mellom paa fanen som vises. */
	int32 GetNumOptions() const;

	void NotifyPlayerDied();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	AHordeGameMode* GetGameMode() const;
	void Handle(EMenyhandling Action);
	/** Nullstiller tiden og flytter tastaturet naar skjermen er byttet. */
	void SyncSide();
	/** Viser eller skjuler horden, og stopper den mens menyen er oppe. */
	void SetRunActive(bool bActive);
	void ApplyInput();
	void TickCamera(float DeltaSeconds);
	/** Vaapenet alene paa Weapon, og ellers figurer som ikke kan spilles ennaa. */
	void TickPodium(float DeltaSeconds);
	void BuildPodium(const FString& WeaponModel);
	void ClearPodium();
	void TickPhotos(float DeltaSeconds);
	bool IsLocked() const;

	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Podium;
	UPROPERTY() TObjectPtr<UIldriFigure> Preview;

	TSharedPtr<SMenyRot> Widget;
	FMenyFlyt Flow;
	EMenyside LastSide = EMenyside::Title;
	bool bReady = false;
	float SideTime = 0.f;
	float OpenTime = 0.f;
	float Clock = 0.f;
	/** Teller ned mens skjermen gaar til svart og tilbake. Byttet skjer midtveis. */
	float CurtainTime = 0.f;
	bool bLeavePending = false;
	int32 ShownFigure = 0;
	int32 PodiumFigure = INDEX_NONE;
	/** None naar det er figuren som staar der. */
	FName PodiumWeapon;

	/** Kamerainnstilling som glir mot maalet for skjermen. X = avstand, Y = sideforskyvning (-1..1), Z = hoeyde. */
	FVector Shot = FVector::ZeroVector;

	int32 PhotoStep = 0;
	float PhotoTime = 0.f;
	bool bPhotoTaken = false;
};
