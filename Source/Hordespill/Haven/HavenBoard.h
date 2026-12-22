#pragma once

#include "CoreMinimal.h"
#include "../Goals/GoalSim.h"

/** Et oenske paa tavlen. Det er et maal med avsender, se FGoal::From. */
struct FHavenNote
{
	FGoalStatus Status;
	/** Med anfoerselstegn, slik hun skrev det. */
	FString Quote;
	/** Spilleren har tatt det imot, og det teller. */
	bool bAccepted = false;

	FName GetFigure() const { return FName(Status.Goal->From); }
};

/** Notice Board. Eier ingen maal selv: tall, framgang, beloenning og lagring er det samme som i Milestones, se GoalSim.h. */
namespace HavenBoard
{
	inline constexpr int32 MaxNotes = 3;

	/** Bare figurer i Figures spoer, med ett oenske om gangen hver. De som er klare staar foerst, saa de som er tatt imot, og saa nye. */
	HORDESPILL_API TArray<FHavenNote> GetNotes(const FGoalFacts& Facts, const FGoalBook& Book, TConstArrayView<FName> Figures);
	/** Tomt for et maal som ikke er skrevet paa tavlen. */
	HORDESPILL_API FString GetQuote(const FGoal& Goal);
}
