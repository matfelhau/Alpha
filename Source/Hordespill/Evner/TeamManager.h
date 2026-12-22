#pragma once

#include "CoreMinimal.h"
#include "../AbilitySim.h"
#include "../HordeRoster.h"
#include "GameFramework/Actor.h"
#include "TeamSim.h"
#include "TeamManager.generated.h"

class UIldriFigure;
struct FRundeEvne;

/** Hjelperne i runden. Hun dukker opp ved siden av spilleren, bruker evnen sin gjennom AAbilityManager og forsvinner. */
UCLASS()
class HORDESPILL_API ATeamManager : public AActor
{
	GENERATED_BODY()

public:
	ATeamManager();
	virtual void Tick(float DeltaSeconds) override;
	void ResetForRun();
	/** Tasten til hjelper 0 eller 1. */
	void Press(int32 Helper);
	/** Rutene paa skjermen. Pace er farten paa ventetiden. */
	void AddShown(TArray<FRundeEvne>& Shown, float Pace) const;
	/** Navn og skade for hver hjelper, til resultatet. */
	void AddDamage(TArray<TPair<FString, double>>& Damage) const;

private:
	struct FHelper
	{
		FName Id;
		FString Name;
		FName Ability;
		EHordeElement Element = EHordeElement::Fire;
		FAbilityCooldown Cooldown;
		float Pressed = 0.f;
		/** Sekunder siden hun kom. Under null naar hun ikke er her. */
		float Age = -1.f;
		float Yaw = 0.f;
	};

	void Enter(int32 Index);
	void BuildFigure(int32 Index);
	void ShowFigure(int32 Index, bool bShow);
	void ClearFigures();

	/** Samme plass som i Helpers. Null uten modell, og da kommer bare evnen. */
	UPROPERTY() TArray<TObjectPtr<UIldriFigure>> Figures;
	TArray<FHelper> Helpers;
	bool bReady = false;
	bool bLinked = false;
};
