#pragma once

#include "CoreMinimal.h"
#include "CardPlan.h"
#include "UObject/Object.h"
#include "CardPlanStore.generated.h"

/** Lagrer kortplanen. Egen seksjon i GameUserSettings.ini, saa resten av innstillingene ikke roeres. */
UCLASS(Config = GameUserSettings)
class HORDESPILL_API UCardPlanStore : public UObject
{
	GENERATED_BODY()

public:
	static UCardPlanStore& Get();

	const FCardPlan& GetPlan() const { return Plan; }
	bool IsAutoPick() const { return bAutoPick; }
	/** Gjelder med en gang, og lagres. */
	void SetPlan(const FCardPlan& NewPlan);
	void SetAutoPick(bool bOn);

	virtual void PostInitProperties() override;

private:
	UPROPERTY(Config) FString Order;
	UPROPERTY(Config) FString Favourites;
	UPROPERTY(Config) bool bAutoPick = false;

	FCardPlan Plan;
};
