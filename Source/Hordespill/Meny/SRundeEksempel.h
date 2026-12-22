#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class AMenyActor;
struct FRundeVisning;

/** Skjermen under runden i liten utgave med eksempeltall, saa valgene i Settings ses med en gang. Tegnes av den ekte SRundeHud. */
class SRundeEksempel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SRundeEksempel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);
	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaSeconds) override;

private:
	TWeakObjectPtr<AMenyActor> Owner;
	TSharedPtr<FRundeVisning> View;
	/** Hvor langt bildet er flyttet av ristingen, som andel av hoeyden. */
	FVector2f Shake = FVector2f(0.f, 0.f);
	float Clock = 0.f;
};
