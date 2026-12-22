#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FiendeModell.generated.h"

class UInstancedStaticMeshComponent;
enum class EHordeKind : uint8;

/** En fiende alene paa plassen til figuren, til Field Guide. Snur seg sakte fram og tilbake. */
UCLASS()
class AFiendeModell : public AActor
{
	GENERATED_BODY()

public:
	AFiendeModell();
	virtual void Tick(float DeltaSeconds) override;

	/** Count viser ingenting. Bygger bare paa nytt naar fienden er en annen. */
	void SetKind(EHordeKind Kind);
	/** Skjult naar denne svarer false. Siden lever videre etter at den er lukket, saa den kan ikke rydde selv. */
	void SetShownWhile(TFunction<bool()> InIsShown) { IsShown = MoveTemp(InIsShown); }

private:
	void Show(EHordeKind Kind);

	TFunction<bool()> IsShown;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Parts;
	EHordeKind Shown;
	/** Midt under foettene, foer skalering. */
	FVector Base = FVector::ZeroVector;
	double Scale = 1.0;
	float Clock = 0.f;
};
