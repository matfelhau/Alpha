#include "Profile.h"

#include "HomeBook.h"
#include "HomeText.h"

TConstArrayView<FPlayerTitle> Profile::GetTitles()
{
	static const FPlayerTitle Titles[] =
	{
		{ FName(), TEXT("Newcomer") },
		{ TEXT("Runs1"), TEXT("Wanderer") },
		{ TEXT("Kills2"), TEXT("Horde Breaker") },
		{ TEXT("Time3"), TEXT("Last One Standing") },
		{ TEXT("BothBosses"), TEXT("Bell and Lantern") },
		{ TEXT("SkitterHunt"), TEXT("Skitter Hunter") },
		{ TEXT("Flowers2"), TEXT("Friend of the Meadow") },
	};
	return Titles;
}

bool Profile::IsUnlocked(const FPlayerTitle& Title, const FGoalFacts& Facts, const FGoalBook& Goals)
{
	if (Title.Goal == FName()) { return true; }
	const FGoal* Goal = GoalRules::Find(Title.Goal);
	return Goal && GoalRules::GetStatus(*Goal, Facts, Goals).State != EGoalState::Open;
}

const FPlayerTitle& Profile::GetTitle(FName Chosen, const FGoalFacts& Facts, const FGoalBook& Goals)
{
	const TConstArrayView<FPlayerTitle> Titles = GetTitles();
	for (const FPlayerTitle& Title : Titles) { if (Title.Goal == Chosen && IsUnlocked(Title, Facts, Goals)) { return Title; } }
	return Titles[0];
}

FName Profile::Move(FName Chosen, int32 Step, const FGoalFacts& Facts, const FGoalBook& Goals)
{
	const TConstArrayView<FPlayerTitle> Titles = GetTitles();
	const FName Now = GetTitle(Chosen, Facts, Goals).Goal;
	int32 Place = 0;
	for (int32 Index = 0; Index < Titles.Num(); ++Index) { if (Titles[Index].Goal == Now) { Place = Index; } }
	const int32 Way = Step < 0 ? -1 : 1;
	// Den foerste er alltid laast opp, saa dette stopper.
	do { Place = (Place + Way + Titles.Num()) % Titles.Num(); } while (!IsUnlocked(Titles[Place], Facts, Goals));
	return Titles[Place].Goal;
}

FString Profile::CleanName(const FString& Typed)
{
	FString Name;
	bool bSpace = false;
	for (int32 Index = 0; Index < Typed.Len() && Name.Len() < MaxName; ++Index)
	{
		const TCHAR Sign = Typed[Index];
		// Mellomrom og styretegn blir ett mellomrom, og aldri i kantene.
		if (static_cast<uint32>(Sign) <= 32u || static_cast<uint32>(Sign) == 127u) { bSpace = Name.Len() > 0; continue; }
		if (bSpace && Name.Len() < MaxName - 1) { Name.AppendChar(TEXT(' ')); }
		bSpace = false;
		Name.AppendChar(Sign);
	}
	return Name.IsEmpty() ? FString(HomeText::DefaultName) : Name;
}

FString Profile::GetName(const FHomeBook& Book) { return CleanName(Book.Name); }

FName Profile::GetFavorite(TConstArrayView<FPlayed> Played)
{
	FName Best;
	int32 Most = 0;
	for (const FPlayed& Each : Played) { if (Each.Runs > Most) { Most = Each.Runs; Best = Each.Character; } }
	return Best;
}
