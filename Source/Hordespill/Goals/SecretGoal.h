#pragma once

#include "CoreMinimal.h"

/** Det et hemmelig maal ser paa. */
enum class ESecretMeasure : uint8 { StillSeconds, UnhurtSeconds, LowestHealth, ShortestRun, Distance, MostAlive, MinuteKills, Bells };

/** Rekordene de hemmelige maalene leser. Kommer fra statistikken. 0 = ikke skjedd. */
struct FSecretFacts
{
	double StillSeconds = 0.0;
	double UnhurtSeconds = 0.0;
	/** Prosent av livet spilleren kom seg tilbake fra. Lavest er best. */
	double LowestHealth = 0.0;
	/** Sekunder. Lavest er best. */
	double ShortestRun = 0.0;
	/** Meter i en runde. */
	double Distance = 0.0;
	double MostAlive = 0.0;
	double MinuteKills = 0.0;
	/** Ganger The Bellwether er slaatt. */
	double Bells = 0.0;
};

/** Et hemmelig maal i tabellen. All tekst paa engelsk. */
struct FSecretGoal
{
	/** Lagret paa disk som sett, saa det kan ikke byttes. */
	const TCHAR* Id = TEXT("");
	ESecretMeasure Measure = ESecretMeasure::StillSeconds;
	double Target = 1.0;
	const TCHAR* Name = TEXT("");
	/** Det som vises foer det er funnet. */
	const TCHAR* Hint = TEXT("");
	/** Hva spilleren gjorde. */
	const TCHAR* Text = TEXT("");
};

/** Secret Goals: skjult til de er klart. Ingenting lagres her, for rekordene forteller om de er funnet. */
namespace SecretGoals
{
	inline const TCHAR* const Title = TEXT("Secrets");
	inline const TCHAR* const Hidden = TEXT("???");

	HORDESPILL_API TConstArrayView<FSecretGoal> GetAll();
	HORDESPILL_API bool IsFound(const FSecretGoal& Secret, const FSecretFacts& Facts);
	HORDESPILL_API int32 CountFound(const FSecretFacts& Facts);
}
