#pragma once

#include "CoreMinimal.h"
#include "HavenSim.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HavenKeeper.generated.h"

struct FHavenTalk;

/** Haven mens spillet er aapent. Tallene kommer fra UHordeProgress og maalene fra UHomeKeeper, og ingenting telles her. */
UCLASS()
class HORDESPILL_API UHavenKeeper : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UHavenKeeper* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const FHavenBook& GetBook() const { return Book; }
	/** Slaar opp i alle rekordene. Kalles naar en side bygges, ikke hver rute. */
	FHavenFacts GetFacts() const;
	/** Lagrer med en gang. false uten aa endre noe hvis stedet ikke kan bygges naa, eller ikke kan lagres. */
	bool Build(EHavenPlace Place);
	bool Reply(const FHavenTalk& Talk, int32 Choice);

private:
	bool Commit(const FHavenBook& Next);

	FHavenBook Book;
	/** false i bilder, som skal vise eksempler og aldri roere filen. */
	bool bSaving = true;
};
