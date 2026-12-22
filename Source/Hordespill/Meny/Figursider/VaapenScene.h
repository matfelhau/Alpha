#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "VaapenScene.generated.h"

class UProceduralMeshComponent;
class UStaticMeshComponent;

/** Modellen av vaapenet, og veggen med straaler bak, mens Inspect Weapon er oppe. Staar hoeyt over enga, saa ingenting annet er i bildet. Ligger paa AMenyActor. */
UCLASS()
class UVaapenScene : public UActorComponent
{
	GENERATED_BODY()

public:
	UVaapenScene();
	/** Finner eller lager den paa menyen. */
	static UVaapenScene& Get(AActor& Menu);
	virtual void TickComponent(float DeltaSeconds, ELevelTick Type, FActorComponentTickFunction* Function) override;

	/** Midten av scenen. */
	static constexpr double Height = 700.0;

private:
	void Clear();
	void Show(FName Id, int32 Stars);

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Weapon;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Wall;
	FName Shown;
};
