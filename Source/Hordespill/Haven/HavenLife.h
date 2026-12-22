#pragma once

#include "CoreMinimal.h"
#include "HavenSim.h"

/** En figur som er hjemme naa. */
struct FHavenVisitor
{
	FName Figure;
	/** Det hun gjoer, paa engelsk. */
	const TCHAR* Doing = TEXT("");
	/** Stedet hun er ved, eller Count naar hun er ute i hagen. */
	EHavenPlace Place = EHavenPlace::Count;
};

/** Who's Home: hvem som er i Haven, og hva de gjoer. Det samme helt til neste runde er spilt. */
namespace HavenLife
{
	inline constexpr int32 MaxHome = 5;

	HORDESPILL_API TArray<FHavenVisitor> GetHome(const FHavenFacts& Facts, const FHavenBook& Book);
}
