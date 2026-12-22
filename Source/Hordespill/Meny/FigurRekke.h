#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FigurRekke.generated.h"

class UIldriFigure;

/** Figurer ved siden av hverandre foran kameraet i menyen, til Compare. */
UCLASS()
class AFigurRekke : public AActor
{
	GENERATED_BODY()

public:
	AFigurRekke();
	virtual void Tick(float DeltaSeconds) override;

	/** Plassene i MenyFigurer::All(), fra venstre, og hvor til siden hver av dem staar i cm. Bygger bare de nye. */
	void SetFigures(const TArray<int32>& Wanted, TConstArrayView<double> Sides);

private:
	/** null naar modellen mangler. */
	UIldriFigure* MakeFigure(int32 Index);
	static void RemoveFigure(UIldriFigure* Figure);

	/** Like lang som Shown. */
	UPROPERTY() TArray<TObjectPtr<UIldriFigure>> Figures;
	TArray<int32> Shown;
};
