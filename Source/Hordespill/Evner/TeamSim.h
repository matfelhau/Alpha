#pragma once

#include "CoreMinimal.h"

/** Team of Three: to figurer hjelper den man spiller, med en evne hver. */
namespace TeamRules
{
	inline constexpr int32 NumHelpers = 2;
	/** Lenger enn egne evner, saa hjelperne er et tillegg og ikke hele kampen. */
	inline constexpr float Cooldown = 15.f;
	/** Hun kommer inn, bruker evnen og forsvinner igjen. */
	inline constexpr float EnterTime = 0.25f;
	inline constexpr float StayTime = 1.6f;
	/** Ringene Lyric slaar som hjelper. Hun har ingen fra foer aa spille om igjen. */
	inline constexpr int32 HelperRings = 3;

	/** Evnen figuren hjelper med: den foerste av hennes egne som virker uten henne paa banen ellers. None = kan ikke hjelpe ennaa. */
	HORDESPILL_API FName GetAssist(const TArray<FName>& Abilities);
}

/** Laget spilleren har valgt. Kjenner ikke figurlisten, saa reglene kan testes alene. */
class HORDESPILL_API FTeamPick
{
public:
	/** Legger til, eller tar bort en som alt er med. false naar laget er fullt, eller Id er den man spiller. */
	bool Toggle(FName Id, FName Leader);
	/** Hjelperne i runden. Den man spiller, er aldri med, selv om hun ble valgt som hjelper foerst. */
	TArray<FName> GetHelpers(FName Leader) const;

private:
	TArray<FName> Picked;
};
