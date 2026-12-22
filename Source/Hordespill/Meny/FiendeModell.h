#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FiendeModell.generated.h"

class UInstancedStaticMeshComponent;
class UPostProcessComponent;
class UProceduralMeshComponent;
enum class EHordeKind : uint8;

/** En fiende alene paa plassen til figuren, til Field Guide, med rammen bak seg og en litt uskarp skog. Snur seg sakte fram og tilbake. */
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
	void ShowFrame();

	TFunction<bool()> IsShown;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Parts;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Frame;
	/** Bare paa mens en fiende vises. */
	UPROPERTY() TObjectPtr<UPostProcessComponent> Blur;
	EHordeKind Shown;
	/** Midt under foettene, foer skalering. */
	FVector Base = FVector::ZeroVector;
	double Scale = 1.0;
	float Clock = 0.f;
};
