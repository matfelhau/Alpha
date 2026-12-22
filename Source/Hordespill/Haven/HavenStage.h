#pragma once

#include "CoreMinimal.h"
#include "../Home/HomeTeam.h"
#include "../Home/MenuScene.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "HavenStage.generated.h"

class AMenyActor;
class UInstancedStaticMeshComponent;
struct FHavenBook;

/** Hagen i Haven, av modellene i skogpakken. Skjult og uten arbeid utenfor Haven, saa runden er som foer. */
UCLASS()
class HORDESPILL_API AHavenGarden : public AActor
{
	GENERATED_BODY()

public:
	AHavenGarden();
	/** Planter paa nytt bare naar nivaaet eller stedene er endret. */
	void Plant(int32 Level, const FHavenBook& Book);

private:
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Models;
	int32 PlantedLevel = INDEX_NONE;
	TArray<FName> PlantedPlaces;
};

/** Det som staar bak sidene i Haven: hagen, hvem som er hjemme, og lyset paa scenen. UHomeStage spoer hver rute, og her tikker ingenting selv. */
UCLASS()
class HORDESPILL_API UHavenStage : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** true naar en av sidene i Haven er oppe. Rekordene leses bare naar siden er byttet. */
	bool Follow(const AMenyActor& Menu);
	const TArray<FTeamPlace>& GetCast() const { return People; }
	/** Scenen er alltid om kvelden. Ellers er lyset det spilleren har valgt. */
	EMenuScene GetScene(EMenuScene Chosen) const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void ReadCast(const AMenyActor& Menu);

	UPROPERTY() TObjectPtr<AHavenGarden> Garden;
	TArray<FTeamPlace> People;
	/** Siden som vises, None utenfor Haven. */
	FName Page;
};
