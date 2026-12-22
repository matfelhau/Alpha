#pragma once

#include "CoreMinimal.h"
#include "../Fiender/EnemyKinds.h"
#include "../HordeRoster.h"
#include "RunCounter.h"
#include "RushRecord.h"
#include "RecordBook.generated.h"

struct FRunRecord;

namespace RecordRules
{
	/** false for feiltrykk og runder uten figur. */
	HORDESPILL_API bool Counts(const FRunRecord& Run);
	/** Skaden fra elementene i runder med to av dem, for den kan ikke deles mellom dem. */
	inline const TCHAR* const CombinedKey = TEXT("Combined");
	/** Skaden fra hjelperne i Team of Three. */
	inline const TCHAR* const TeamKey = TEXT("Team");
	/** Kortere runder er feiltrykk og teller ikke. */
	inline constexpr float MinSeconds = 5.f;
	/** Saa lenge maa en runde vare for aa telle som fullfoert med elementet. Forslag, kan endres fritt. */
	inline constexpr float CompletedSeconds = 180.f;
	inline constexpr int32 MaxAmount = 999999999;
	inline constexpr int32 NumMarks = 5;

	/** Drapene som gir hvert merke i Field Guide, stigende. De vises bare. Tallene er forslag og kan endres fritt. */
	HORDESPILL_API TConstArrayView<int32> GetMarks(EHordeKind Kind);
	/** Merkene spilleren har for saa mange drap. */
	HORDESPILL_API int32 CountMarks(EHordeKind Kind, int32 Kills);
	/** Navnet fienden er lagret under. Kan ikke byttes. */
	HORDESPILL_API FName GetKey(EHordeKind Kind);
	/** Navnet elementet er lagret under. Kan ikke byttes. */
	HORDESPILL_API FName GetKey(EHordeElement Element);
	/** Fire naar navnet er ukjent. */
	HORDESPILL_API EHordeElement GetElement(FName Key);
}

struct FBossFight
{
	EHordeKind Kind = EHordeKind::Count;
	float Seconds = 0.f;
	bool bDefeated = false;
	/** Sekunder ut i runden da kampen var over. */
	float At = 0.f;
};

/** Det rekordene trenger aa vite om en runde som er over. */
struct FRunRecord
{
	FName Character;
	EHordeElement Element = EHordeElement::Fire;
	float Seconds = 0.f;
	int32 Level = 1;
	int32 Kills = 0;
	int32 KillsByKind[EnemyKinds::Num] = {};
	TArray<FBossFight> Fights;
	/** false naar runden ble avbrutt. */
	bool bDied = false;
	/** Runden er i historien eller Boss Rush. Den har en slutt, og kan ikke vaere rekord for lengste tid. */
	bool bStory = false;
	/** Til den detaljerte statistikken. */
	FRunTally Tally;
};

/** En figur. Navnene paa feltene under er lagret paa disk, saa de kan ikke byttes. */
USTRUCT()
struct FCharacterRecord
{
	GENERATED_BODY()

	UPROPERTY() int32 Runs = 0;
	UPROPERTY() float Best = 0.f;
	UPROPERTY() int32 Kills = 0;
	UPROPERTY() int32 Bosses = 0;
	/** Fullfoerte runder med hvert element. */
	UPROPERTY() TMap<FName, int32> Completed;
};

USTRUCT()
struct FEnemyRecord
{
	GENERATED_BODY()

	UPROPERTY() int32 Kills = 0;
	/** Flest i en runde. */
	UPROPERTY() int32 MostInRun = 0;
	/** Raskeste seier. 0 = ingen, og alltid 0 for vanlige fiender. */
	UPROPERTY() float Fastest = 0.f;
	/** Rundene som endte mens bossen levde. */
	UPROPERTY() int32 Losses = 0;
	/** Figuren med raskeste seier, eller flest i en runde. */
	UPROPERTY() FName BestCharacter;
	/** Spillerens egen dato. 0 = ikke moett. */
	UPROPERTY() FDateTime Met = FDateTime(0);
};

USTRUCT()
struct FBestRun
{
	GENERATED_BODY()

	UPROPERTY() FName Character;
	UPROPERTY() float Seconds = 0.f;
	UPROPERTY() int32 Level = 0;
	UPROPERTY() int32 Kills = 0;
	/** Bossene som ble slaatt, i rekkefoelge. */
	UPROPERTY() TArray<FName> Bosses;
};

/** Alt som er spilt til naa. */
USTRUCT()
struct HORDESPILL_API FRecordBook
{
	GENERATED_BODY()

	UPROPERTY() TMap<FName, FCharacterRecord> Characters;
	UPROPERTY() TMap<FName, FEnemyRecord> Enemies;
	UPROPERTY() FBestRun Longest;
	UPROPERTY() double Seconds = 0.0;
	UPROPERTY() FRushRecord Rush;

	/** false uten aa endre noe naar runden ikke teller. */
	bool Add(const FRunRecord& Run, const FDateTime& Now);

	int32 GetRuns() const;
	int32 GetKills() const;
	int32 GetBosses() const;
	/** Fullfoerte runder med figuren og elementet. */
	int32 GetCompleted(FName Character, EHordeElement Element) const;
	/** Tomme tall for en fiende som ikke er moett. */
	const FEnemyRecord& GetEnemy(EHordeKind Kind) const;

	/** Oedelagte tall fra disk skal ikke gi minus eller for mye. */
	void Limit();
};
