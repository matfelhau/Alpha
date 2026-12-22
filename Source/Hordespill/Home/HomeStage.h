#pragma once

#include "CoreMinimal.h"
#include "MenuScene.h"
#include "Subsystems/WorldSubsystem.h"
#include "HomeStage.generated.h"

class AHomeTeam;
class AMenyActor;
enum class EMenyside : uint8;

/** Det som skjer bak hovedmenyen: lyset, laget, prikkene, og kortet etter en oppdatering. Leser menyen hver rute, og endrer ingenting i den. */
UCLASS()
class HORDESPILL_API UHomeStage : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaSeconds) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void TickLight(const AMenyActor& Menu, float DeltaSeconds);
	void TickTeam(const AMenyActor& Menu, float DeltaSeconds);
	void TickNews(AMenyActor& Menu);

	UPROPERTY() TObjectPtr<AHomeTeam> Team;
	EMenuScene Scene = EMenuScene::Count;
	FSceneLight From;
	FSceneLight Light;
	/** 0..1 paa vei til Scene. */
	float Way = 1.f;
	/** Siden prikkene sist ble sett etter for. */
	int32 LastSide = INDEX_NONE;
	bool bVersionChecked = false;
	/** En side i Haven er oppe, og den bestemmer hvem som staar der. */
	bool bHaven = false;
};
