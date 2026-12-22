#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "HjelperScene.generated.h"

class UIldriFigure;

/** Hjelperne som staar paa hver side av figuren mens Prepare er oppe. Ligger paa AMenyActor og rydder etter seg naar siden lukkes. */
UCLASS()
class UHjelperScene : public UActorComponent
{
	GENERATED_BODY()

public:
	UHjelperScene();
	/** Finner eller lager den paa menyen. */
	static UHjelperScene& Get(AActor& Menu);
	virtual void TickComponent(float DeltaSeconds, ELevelTick Type, FActorComponentTickFunction* Function) override;

	static constexpr int32 NumPlaces = 2;

private:
	void Show(int32 Place, FName Id, float DeltaSeconds);
	void Clear(int32 Place);

	UPROPERTY() TObjectPtr<UIldriFigure> Figures[NumPlaces];
	FName Shown[NumPlaces];
};
