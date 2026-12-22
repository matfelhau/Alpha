#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Meny/HudLag.h"
#include "Meny/RundeRo.h"
#include "HordeHUD.generated.h"

class AHordeGameMode;
class AIldriPawn;
class SRundeHud;
class UFont;
struct FRundeEvne;
struct FRundeVisning;

/**
 * Samler tallene til skjermen under runden, som tegnes av SRundeHud. Rop, hint, roed kant og reserven for menyene tegnes med Canvas.
 */
UCLASS()
class HORDESPILL_API AHordeHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
	/** Evnene med egen tast, i rekkefoelgen de skal staa. Settes hver rute av den som eier dem. Tom liste viser ingen. */
	void SetAbilities(const TArray<FRundeEvne>& Abilities);
	/** Et lag bruker plassen under klokken. Ropet ved nytt nivaa gaar da ned og blir mindre. */
	void SetHeadline(bool bNow) { bHeadline = bNow; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	/** Y er midten av linja. Size er punktstoerrelse ved 1080p. */
	void PutText(const FString& Line, float X, float Y, float Size, const FLinearColor& Tint, bool bCentre, bool bBold);
	void ReadPlayer(const AHordeGameMode& GameMode, const AIldriPawn& Ildri, float DeltaSeconds);
	/** Er noen i naerheten, eller skjer det noe hun maa se? */
	void ReadCalm(const AHordeGameMode& GameMode, const AIldriPawn& Ildri, float DeltaSeconds);
	/** Buene og tallet for de siste treffene. */
	void ReadHits(const AIldriPawn& Ildri, float RunTime);
	void ReadNumbers(const AHordeGameMode& GameMode);
	/** Pilene mot det som er utenfor skjermen. */
	void ReadArrows(const AHordeGameMode& GameMode, const AIldriPawn& Ildri);
	void AddArrow(const FVector& From, const FVector2f& Target, FName Icon, const FLinearColor& Tint, const FString& Name);
	void ReadPowerups(const AHordeGameMode& GameMode);
	void ReadBoss(const AHordeGameMode& GameMode, float DeltaSeconds);
	void CountFps();
	/** Ropet ved nytt nivaa. */
	void DrawLevelUp(const AHordeGameMode& GameMode);
	/** Varselet foer en boss kommer. */
	void DrawWarning(const AHordeGameMode& GameMode);
	void DrawHint(float RunTime);
	void DrawEdges(const FLinearColor& Tint, float Strength);
	void DrawDeathScreen(const AHordeGameMode& GameMode);

	UPROPERTY() TObjectPtr<UFont> HudFont;

	TSharedPtr<FRundeVisning> View;
	TSharedPtr<SRundeHud> Meters;
	/** Det andre filer har meldt inn, se Meny/HudLag.h. */
	FRundeLagListe ExtraLayers;

	float Unit = 1.f;
	float ScreenW = 0.f;
	float ScreenH = 0.f;

	float LastHealth = -1.f;
	float HurtFlash = 0.f;
	FRundeHeling Healing;
	FRundeRo Quiet;
	/** Lest noen ganger i sekundet, ikke hver rute. */
	bool bEnemyNear = true;
	float NearAge = 0.f;
	float DeathTime = 0.f;
	bool bHeadline = false;
	/** Det powerupene sist ble lest med, saa listen bare bygges naar noe er nytt. */
	int32 PowerupsTaken = INDEX_NONE;

	float FpsSeconds = 0.f;
	int32 FpsFrames = 0;
};
