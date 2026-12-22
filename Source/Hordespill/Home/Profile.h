#pragma once

#include "CoreMinimal.h"
#include "../Goals/GoalSim.h"

struct FHomeBook;

/** En tittel spilleren kan vise paa profilen. */
struct FPlayerTitle
{
	/** Maalet som gir den. None = den alle har fra start. */
	FName Goal;
	const TCHAR* Text = TEXT("");
};

namespace Profile
{
	inline constexpr int32 MaxName = 16;

	/** Titlene i rekkefoelge. Navnene er forslag. */
	HORDESPILL_API TConstArrayView<FPlayerTitle> GetTitles();
	/** Maalet er naadd, enten beloenningen er hentet eller ikke. */
	HORDESPILL_API bool IsUnlocked(const FPlayerTitle& Title, const FGoalFacts& Facts, const FGoalBook& Goals);
	/** Den valgte, eller den alle har naar den valgte ikke finnes eller ikke er laast opp. */
	HORDESPILL_API const FPlayerTitle& GetTitle(FName Chosen, const FGoalFacts& Facts, const FGoalBook& Goals);
	/** Neste tittel som er laast opp. Gaar rundt i endene. */
	HORDESPILL_API FName Move(FName Chosen, int32 Step, const FGoalFacts& Facts, const FGoalBook& Goals);

	/** Uten linjeskift og doble mellomrom, og ikke for langt. Tom blir standardnavnet. */
	HORDESPILL_API FString CleanName(const FString& Typed);
	HORDESPILL_API FString GetName(const FHomeBook& Book);

	struct FPlayed
	{
		FName Character;
		int32 Runs = 0;
	};
	/** Den som er spilt mest. Er to like, vinner den foerste. None naar ingen er spilt. */
	HORDESPILL_API FName GetFavorite(TConstArrayView<FPlayed> Played);
}
