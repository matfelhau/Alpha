#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "ElementRom.h"
#include "RomScene.generated.h"

class UPrimitiveComponent;
class UProceduralMeshComponent;

/** Viser Element Room mens Characters er oppe, og skjuler enga saa lenge. Ligger paa AMenyActor. */
UCLASS()
class URomScene : public UActorComponent
{
	GENERATED_BODY()

public:
	URomScene();
	/** Finner eller lager den paa menyen. */
	static URomScene& Get(AActor& Menu);
	/** Fargene slik M_ToonVertex vil ha dem, for flater som lyser selv. */
	static TArray<FColor> Pack(const TArray<FLinearColor>& Colors);
	virtual void TickComponent(float DeltaSeconds, ELevelTick Type, FActorComponentTickFunction* Function) override;

private:
	enum ESection { Sheet, Shadow, Motes };
	void SetShown(bool bWanted);
	/** Skjuler enga, eller viser det som ble skjult. */
	void SetMeadowHidden(bool bHidden);
	void Paint(int32 Section, const ElementRom::FFlate& Surface);

	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Room;
	TArray<TWeakObjectPtr<UPrimitiveComponent>> Hidden;
	/** Brukes om igjen i hver rute. */
	ElementRom::FFlate Work;
	TArray<FColor> Packed;
	/** Tegnene som er i luften naa. De krymper bort foer de nye kommer. */
	FString Element;
	FLinearColor Tint = FLinearColor::Black;
	float Light = 0.f;
	float Grow = 0.f;
	float Clock = 0.f;
	bool bShown = false;
};
