#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HordeHUD.generated.h"

class ABossManager;
class AHordeGameMode;
class AIldriPawn;
class UFont;

/** Liv, tid, drepte, antall fiender, FPS og doedsskjerm. Tegnes med Canvas. */
UCLASS()
class HORDESPILL_API AHordeHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	/** Y er midten av linja. Size er punktstoerrelse ved 1080p. */
	void PutText(const FString& Line, float X, float Y, float Size, const FLinearColor& Tint, bool bCentre, bool bBold);
	void DrawHealthBar(const AIldriPawn& Ildri, float DeltaSeconds);
	void DrawCounters(const AHordeGameMode& GameMode);
	void DrawFps();
	/** EXP-maaler langs toppen, og nivaa. */
	void DrawExp(const AHordeGameMode& GameMode, float DeltaSeconds);
	/** Navn og liv paa bossen under tiden, og varselet foer den kommer. */
	void DrawBoss(float DeltaSeconds);
	void DrawHint(float RunTime);
	void DrawEdges(const FLinearColor& Tint, float Strength);
	void DrawDeathScreen(const AHordeGameMode& GameMode);

	UPROPERTY() TObjectPtr<UFont> HudFont;
	UPROPERTY() TObjectPtr<ABossManager> Bosses;

	float Unit = 1.f;
	float ScreenW = 0.f;
	float ScreenH = 0.f;

	float LastHealth = -1.f;
	/** Etterslep i livslinja, viser hvor mye som nettopp forsvant. */
	float TrailHealth = 0.f;
	float HurtFlash = 0.f;
	float DeathTime = 0.f;
	float ShownExp = 0.f;
	/** Etterslep i livet til bossen, og hvor synlig maaleren er. */
	float TrailBoss = 0.f;
	float ShownBoss = 0.f;

	float FpsSeconds = 0.f;
	int32 FpsFrames = 0;
	int32 ShownFps = 0;
};
