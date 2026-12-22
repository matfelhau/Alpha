#pragma once

#include "CoreMinimal.h"
#include "../Goals/SecretGoal.h"
#include "HomeStore.h"
#include "News.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HomeKeeper.generated.h"

/** Maalene og hovedmenyen mens spillet er aapent. Tallene kommer fra UHordeProgress, og ingenting telles her. */
UCLASS()
class HORDESPILL_API UHomeKeeper : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UHomeKeeper* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const FHomeBook& GetHome() const { return Data.Home; }
	const FGoalBook& GetGoals() const { return Data.Goals; }
	/** Lagrer med en gang. */
	void SetHome(const FHomeBook& Home);

	/** Alt som er oppnaadd til naa. */
	FGoalFacts GetFacts() const;
	FSecretFacts GetSecretFacts() const;
	/** Starlight for et oppdrag i runden. false naar det ikke kunne lagres. */
	bool Reward(int32 Starlight);
	/** Krysser av maalet og legger Starlight i lommeboken. false uten aa endre noe hvis det ikke er klart, eller ikke kan lagres. */
	bool Claim(FName Goal);
	void TogglePin(FName Goal);
	/** Tar imot et oenske fra en figur, saa det begynner aa telle. false uten aa endre noe hvis det ikke gaar, eller ikke kan lagres. */
	bool Accept(FName Goal);

	/** Ser etter nyheter paa nytt. Kalles naar hovedmenyen aapnes. */
	void RefreshNews();
	/** Teksten ved siden av prikken paa et valg i hovedmenyen. Tom naar det ikke er noe nytt. */
	FString GetNews(FName Place) const;
	/** Siden er aapnet, saa prikken er borte neste gang. */
	void MarkSeen(FName Place);

private:
	bool Save();

	FHomeSave Data;
	TArray<FNewsItem> Items;
	/** false i bilder, som skal vise eksempler og aldri roere filen. */
	bool bSaving = true;
};
