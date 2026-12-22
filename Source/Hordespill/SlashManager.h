#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SlashSim.h"
#include "SlashManager.generated.h"

class AIldriPawn;
class UInstancedStaticMeshComponent;

/** Slash, hugget til Aurora, og Reap, ljaasveipet til Juniper. Treffer alt i buen foran henne. */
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
	/** Tallene for den valgte figuren, elementet og vaapenet. false naar hun ikke sveiper. */
	bool GetSettings(const AIldriPawn& Ildri, FSlashSettings& Out) const;
	void Draw(const FVector& Center);

	/** Lysstripa etter vaapenet. */
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Trail;

	FSlashSim Sim;
	FLinearColor Color = FLinearColor::White;
	bool bHidden = true;
	bool bLinked = false;
};
