#pragma once

#include "CoreMinimal.h"
#include "HavenSim.h"

/** Det som maa ha skjedd foer en samtale kommer. */
enum class EHavenMoment : uint8
{
	Always,
	/** Runder med figuren, Value. */
	RunsWith,
	/** Runder i alt, Value. */
	Runs,
	/** Lengste runde i sekunder, Value. */
	LongestRun,
	/** Seire over bosser i alt, Value. */
	BossWins,
	BothBosses,
	/** Stedet Value er bygget. */
	Place,
	/** Oensket hennes paa tavlen, maalet Goal, er innfridd. */
	Wish
};

/** En kort samtale: hun sier noe, spilleren velger ett av to svar, og hun svarer paa det. */
struct FHavenTalk
{
	/** Lagret paa disk, saa det kan ikke byttes. */
	const TCHAR* Id = TEXT("");
	const TCHAR* Figure = TEXT("");
	EHavenMoment Moment = EHavenMoment::Always;
	int32 Value = 0;
	const TCHAR* Goal = TEXT("");
	const TCHAR* Line = TEXT("");
	const TCHAR* Replies[2] = {};
	const TCHAR* Answers[2] = {};
};

namespace HavenTalk
{
	/** Alle samtalene, paa engelsk. Tekstene er forslag til Mathias har lest dem. */
	HORDESPILL_API TConstArrayView<FHavenTalk> All();
	HORDESPILL_API bool IsOpen(const FHavenTalk& Talk, const FHavenFacts& Facts, const FHavenBook& Book);
	/** Det hun vil snakke om naa. Den foerste er alltid en hilsen, og saa kommer oeyeblikkene. null naar alt er sagt. */
	HORDESPILL_API const FHavenTalk* GetNew(FName Figure, const FHavenFacts& Facts, const FHavenBook& Book);
	/** Husker svaret. false uten aa endre noe for et ukjent svar eller en samtale som er ferdig. */
	HORDESPILL_API bool Reply(const FHavenTalk& Talk, int32 Choice, FHavenBook& Book);
}
