#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SlashSim.h"
#include "SlashManager.generated.h"

class AIldriPawn;
class UInstancedStaticMeshComponent;

/** Radiant Arc, armsveipet til Aurora, og Reap, det store sveipet til Juniper. Treffer alt i buen foran henne. */
UCLASS()
class HORDESPILL_API ASlashManager : public AActor
{
	GENERATED_BODY()

public:
	ASlashManager();
	void ResetForRun();
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	/** Tallene for den valgte figuren, elementet, kortene og vaapenet. false naar hun ikke sveiper. */
	bool GetSettings(const AIldriPawn& Ildri, FSlashSettings& Out) const;
	void Draw(const AIldriPawn* Ildri);

	/** Loev og blomsterblader som foelger haanden i Reap. */
	void AddPetals(const FVector& Base, bool bShow, TArray<FTransform>& Parts, TArray<float>& Data) const;

	/** Lysbuen etter haanden. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Trail;

	FSlashSim Sim;
	FLinearColor Color = FLinearColor::White;
	bool bPetals = false;
	bool bHidden = true;
	bool bLinked = false;
};
