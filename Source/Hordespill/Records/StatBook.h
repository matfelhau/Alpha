#pragma once

#include "CoreMinimal.h"
#include "RunCounter.h"
#include "StatBook.generated.h"

struct FRunRecord;

/** Et kort gjennom alle rundene. Navnene paa feltene i denne filen er lagret paa disk, saa de kan ikke byttes. */
USTRUCT()
struct FCardRecord
{
	GENERATED_BODY()

	UPROPERTY() int32 Offered = 0;
	UPROPERTY() int32 Picked = 0;
	UPROPERTY() int32 Granted = 0;
	UPROPERTY() int32 BestStars = 0;
	UPROPERTY() int32 BestLevel = 0;
	/** Rundene spilleren hadde det i. */
	UPROPERTY() int32 Runs = 0;
	UPROPERTY() float LongestRun = 0.f;
	/** Rundene der det sto for mest av skaden. */
	UPROPERTY() int32 Best = 0;
	/** Rundene med det, etter figur. */
	UPROPERTY() TMap<FName, int32> With;
	/** Spillerens egen dato. 0 = ikke funnet. */
	UPROPERTY() FDateTime Found = FDateTime(0);

	bool IsFound() const { return Runs > 0; }
};

/** En rekord fra en enkelt runde. */
USTRUCT()
struct FPeakRecord
{
	GENERATED_BODY()

	UPROPERTY() double Value = 0.0;
	UPROPERTY() FName Character;
	UPROPERTY() FDateTime When = FDateTime(0);
};

/** En figur, bare fra runder som er talt her. */
USTRUCT()
struct FCharacterStat
{
	GENERATED_BODY()

	UPROPERTY() int32 Runs = 0;
	UPROPERTY() int32 Kills = 0;
	UPROPERTY() double Seconds = 0.0;
	UPROPERTY() double Damage = 0.0;
	UPROPERTY() double Distance = 0.0;
	UPROPERTY() int32 Hits = 0;
};

USTRUCT()
struct FPastCard
{
	GENERATED_BODY()

	UPROPERTY() FName Key;
	UPROPERTY() int32 Level = 0;
};

/** Kortet som sto for mest av skaden. Uten Key naar ingen kort gjorde det, eller runden er fra foer dette ble talt. */
USTRUCT()
struct FPastBest
{
	GENERATED_BODY()

	UPROPERTY() FName Key;
	/** Hele prosent av all skaden. */
	UPROPERTY() int32 Percent = 0;
	UPROPERTY() int32 Stars = 0;
	/** Rundene det hadde vaert best foer denne. */
	UPROPERTY() int32 Before = 0;
};

/** Et oeyeblikk i en av de siste rundene. 0 = har ikke skjedd, eller runden er fra foer dette ble talt. */
USTRUCT()
struct FPastMark
{
	GENERATED_BODY()

	UPROPERTY() double Value = 0.0;
	/** Sekunder ut i runden. */
	UPROPERTY() float Time = 0.f;
};

/** En av de siste rundene. */
USTRUCT()
struct FPastRun
{
	GENERATED_BODY()

	/** Da runden var over. */
	UPROPERTY() FDateTime When = FDateTime(0);
	UPROPERTY() FName Character;
	UPROPERTY() FName Element;
	UPROPERTY() float Seconds = 0.f;
	UPROPERTY() int32 Level = 0;
	UPROPERTY() int32 Kills = 0;
	UPROPERTY() int32 BestMinute = 0;
	UPROPERTY() double Damage = 0.0;
	UPROPERTY() double Distance = 0.0;
	UPROPERTY() int32 Hits = 0;
	/** false naar runden ble avbrutt. */
	UPROPERTY() bool bDied = false;
	/** Den som slo til sist. Tom naar det ikke er kjent, eller runden ble avbrutt. */
	UPROPERTY() FName EndedBy;
	UPROPERTY() TArray<FName> Bosses;
	UPROPERTY() TArray<FPastCard> Cards;
	UPROPERTY() FPastMark BiggestHit;
	UPROPERTY() FPastMark Streak;
	UPROPERTY() FPastMark Closest;
	/** Veien, med PathStep sekunder mellom punktene, i cm. Tom for runder fra foer dette ble talt. */
	UPROPERTY() float PathStep = 0.f;
	UPROPERTY() TArray<FVector2f> Path;
	/** Drapene fram til hvert punkt. */
	UPROPERTY() TArray<int32> PathKills;
	/** Tidspunktene bossene falt, og kistene ble aapnet. */
	UPROPERTY() TArray<float> BossTimes;
	UPROPERTY() TArray<float> ChestTimes;
	UPROPERTY() FPastBest BestCard;
	/** Spilleren foerst. Tom for runder fra foer dette ble talt. */
	UPROPERTY() TArray<FRunMate> Team;

	int32 GetLevel(FName Card) const;
	bool HasPath() const { return PathStep > 0.f && Path.Num() > 1 && PathKills.Num() == Path.Num(); }
	/** Plassen paa veien ved et tidspunkt. Bare naar HasPath. */
	FVector2f GetPlace(float Time) const;
};

namespace StatRules
{
	/** Saa mange runder huskes hver for seg. */
	inline constexpr int32 MaxRuns = 100;
	inline constexpr int32 NumHours = 7 * 24;
}

/**
 * Den detaljerte statistikken. Andre kan lese alt herfra med Get, GetPeak, GetCard og Past.
 * Telles fra den foerste runden etter at dette kom, saa tallene kan vaere lavere enn i FRecordBook.
 */
USTRUCT()
struct HORDESPILL_API FStatBook
{
	GENERATED_BODY()

	UPROPERTY() int32 Runs = 0;
	UPROPERTY() int32 Kills = 0;
	UPROPERTY() double Seconds = 0.0;
	UPROPERTY() TMap<FName, double> Sums;
	UPROPERTY() TMap<FName, FPeakRecord> Peaks;
	UPROPERTY() TMap<FName, FCardRecord> Cards;
	UPROPERTY() TMap<FName, FCharacterStat> Characters;
	/** Skaden etter det som gjorde den. */
	UPROPERTY() TMap<FName, double> Damage;
	/** Treff paa spilleren, og rundene som endte, etter fienden. Unknown naar det ikke er kjent hvem. */
	UPROPERTY() TMap<FName, int32> HitsBy;
	UPROPERTY() TMap<FName, int32> EndedBy;
	/** Avbrutte runder. */
	UPROPERTY() int32 Abandoned = 0;
	/** Sekunder spilt i hver time av uken, fra mandag kl. 00. Tom foer den foerste runden. */
	UPROPERTY() TArray<float> Hours;
	/** Eldst foerst. */
	UPROPERTY() TArray<FPastRun> Past;
	UPROPERTY() FDateTime First = FDateTime(0);
	/** Den siste dagen det ble spilt. */
	UPROPERTY() FDateTime LastDay = FDateTime(0);
	UPROPERTY() int32 Days = 0;
	/** Dager paa rad. */
	UPROPERTY() int32 Streak = 0;
	UPROPERTY() int32 BestStreak = 0;

	/** false uten aa endre noe naar runden ikke teller. */
	bool Add(const FRunRecord& Run, const FDateTime& Now);

	double Get(ERunSum Sum) const;
	/** Verdien er 0 naar det ikke har skjedd. */
	const FPeakRecord& GetPeak(ERunPeak Peak) const;
	/** Tomme tall for et kort som ikke er funnet. */
	const FCardRecord& GetCard(FName Key) const;

	/** Oedelagte tall fra disk skal ikke gi minus eller for mye. */
	void Limit();
};
