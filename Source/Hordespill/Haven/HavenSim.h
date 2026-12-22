#pragma once

#include "CoreMinimal.h"
#include "../Fiender/EnemyKinds.h"
#include "HavenSim.generated.h"

/** Stedene i Haven. De tre siste velger spilleren rekkefoelgen paa. */
enum class EHavenPlace : uint8 { Board, Trophies, Workshop, Library, Stage, Count };

/** Det Haven husker mellom gangene. Navnene paa feltene er lagret paa disk, saa de kan ikke byttes. */
USTRUCT()
struct HORDESPILL_API FHavenBook
{
	GENERATED_BODY()

	/** Stedene spilleren har valgt, i den rekkefoelgen de ble bygget. Se HavenRules::GetKey. */
	UPROPERTY() TArray<FName> Built;
	/** Samtalene som er ferdige, og svaret spilleren ga. */
	UPROPERTY() TMap<FName, int32> Talks;

	/** Navn som ikke finnes i denne versjonen, beholdes, saa ingenting er borte etter et bytte. */
	void Limit();
};

/** Alt Haven trenger aa vite om det som er spilt. Kommer fra rekordene og maalene, og ingenting telles her. */
struct FHavenFacts
{
	int32 Runs = 0;
	float LongestRun = 0.f;
	int32 WinsByKind[EnemyKinds::Num] = {};
	bool bBothBossesInRun = false;
	/** Figurene som kan spilles, i rekkefoelgen de staar i figurlisten. */
	TArray<FName> Figures;
	/** Runder med hver av dem. */
	TMap<FName, int32> RunsWith;
	/** Maalene beloenningen er hentet for. */
	TArray<FName> Claimed;

	int32 GetWins() const;
};

/** Haven vokser med rundene som er spilt, uansett hvordan de gikk. Tallene er forslag og kan endres fritt. */
namespace HavenRules
{
	inline constexpr int32 MaxLevel = 5;
	inline constexpr int32 NumPlaces = static_cast<int32>(EHavenPlace::Count);
	/** Rundene som trengs til hvert nivaa. Det foerste har man fra start. */
	inline constexpr int32 Runs[MaxLevel] = { 0, 1, 3, 6, 10 };
	/** Fra dette nivaaet velger spilleren hva som bygges, ett sted per nivaa. */
	inline constexpr int32 FirstChoice = 3;

	/** Navnet stedet er lagret under. Kan ikke byttes. */
	HORDESPILL_API FName GetKey(EHavenPlace Place);
	/** Stedene spilleren velger mellom. */
	HORDESPILL_API TConstArrayView<EHavenPlace> GetChoices();

	/** 1 til MaxLevel. */
	HORDESPILL_API int32 GetLevel(int32 RunsPlayed);
	/** Hvor langt det er kommet mot neste nivaa, 0..1. 1 paa det hoeyeste. */
	HORDESPILL_API float GetProgress(int32 RunsPlayed);
	/** Runder igjen til neste nivaa. 0 paa det hoeyeste. */
	HORDESPILL_API int32 GetRunsLeft(int32 RunsPlayed);
	/** Stedet neste nivaa aapner. Count naar spilleren faar velge, eller Haven er ferdig. */
	HORDESPILL_API EHavenPlace GetNext(int32 RunsPlayed);

	HORDESPILL_API bool IsOpen(EHavenPlace Place, int32 RunsPlayed, const FHavenBook& Book);
	/** Steder spilleren kan bygge naa. */
	HORDESPILL_API int32 CountPending(int32 RunsPlayed, const FHavenBook& Book);
	/** false uten aa endre noe naar stedet ikke kan velges. */
	HORDESPILL_API bool Build(EHavenPlace Place, int32 RunsPlayed, FHavenBook& Book);
}
