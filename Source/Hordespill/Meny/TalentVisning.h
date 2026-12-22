#pragma once

#include "CoreMinimal.h"
#include "../Talents/TalentSim.h"

struct FMenyEvne;

/** Ett av de tre talentene, slik siden viser det. */
struct FTalentRad
{
	FString Name;
	FString Text;
	/** Trail eller Burst. None gir tegnet for elementet. */
	FName Icon;
	/** Hva nivaa 3 og 5 gjoer med evnen. Tomme naar det ikke kan loves ennaa. */
	FString LevelThree;
	FString LevelFive;
	int32 Level = 1;
	/** Evnen virker i spillet. */
	bool bAbility = false;
	/** Talentet kan oppgraderes. */
	bool bReady = false;
};

/** Alt Talents-siden viser. Rene tall og tekster, saa det kan testes uten vindu. */
struct FTalentVisning
{
	TArray<FTalentRad> Rows;
	int32 Marked = 0;
	int32 Embers = 0;
	int32 Price = 0;
	ETalentAnswer Answer = ETalentAnswer::NotMade;
	/** Siste kjoep ble ikke lagret, og gjelder derfor ikke. */
	bool bSaveFailed = false;

	/** Embers vises foerst naar figuren har noe aa bruke dem paa. */
	bool HasPrices() const { return Rows.ContainsByPredicate([](const FTalentRad& Row) { return Row.bReady; }); }
	/** bAllReady viser alt som ferdig, til bilder av siden. */
	static HORDESPILL_API FTalentVisning Read(FName Figure, const TArray<FMenyEvne>& Abilities, const FTalentBook& Book, int32 InEmbers, int32 InMarked, bool bAllReady = false);
};
