#include "HavenBoard.h"

#include "../Meny/RundeVisning.h"

namespace
{
	/** Teksten til oenskene i Goals/GoalSim.cpp. {0} er tallet. Forslag til Mathias har lest dem. */
	struct FWishText
	{
		const TCHAR* Goal;
		const TCHAR* Quote;
	};

	constexpr FWishText Texts[] =
	{
		{ TEXT("WishAurora1"), TEXT("Show {0} of the big ones the way out.") },
		{ TEXT("WishAurora2"), TEXT("Come home {0} times. I will leave the light on.") },
		{ TEXT("WishJuniper1"), TEXT("Turn {0} of them into flowers.") },
		{ TEXT("WishJuniper2"), TEXT("{0} more flowers. I found an empty corner.") },
		{ TEXT("WishLyric1"), TEXT("I need a crowd. {0} should do it.") },
		{ TEXT("WishLyric2"), TEXT("Bigger tour. {0} tickets. Go!") },
		{ TEXT("WishTamsin1"), TEXT("Chase off {0} of them. I am keeping count.") },
		{ TEXT("WishTamsin2"), TEXT("{0} Skitters. They think they are faster than me.") },
		{ TEXT("WishClementine1"), TEXT("{0} Skitters. They ate my cake.") },
		{ TEXT("WishClementine2"), TEXT("I am baking for {0} nights. Come back hungry.") },
		{ TEXT("WishIsolde1"), TEXT("{0} Thornbacks. They stepped on my dress.") },
		{ TEXT("WishIsolde2"), TEXT("{0} Lampwisps. I cannot sleep with the lights on.") },
		{ TEXT("WishSable1"), TEXT("{0} bosses. Do not be late.") },
		{ TEXT("WishSable2"), TEXT("{0} bosses. Take your time. I have plenty.") },
		{ TEXT("WishOdette1"), TEXT("{0} Lampwisps. They are all over my margins.") },
		{ TEXT("WishOdette2"), TEXT("{0} Lancers. They keep poking holes in the paper.") },
		{ TEXT("WishLuna1"), TEXT("{0} flowers, please. I want to lie down in them.") },
		{ TEXT("WishLuna2"), TEXT("Stay out for {0} nights. Tell me about the stars.") },
		{ TEXT("WishVesper1"), TEXT("{0} Lancers. They are standing on my road home.") },
		{ TEXT("WishVesper2"), TEXT("{0} Thornbacks. They block the long way.") },
	};

	int32 GetRank(const FHavenNote& Note) { return Note.Status.State == EGoalState::Ready ? 0 : Note.bAccepted ? 1 : 2; }
}

FString HavenBoard::GetQuote(const FGoal& Goal)
{
	for (const FWishText& Each : Texts)
	{
		if (FName(Each.Goal) == FName(Goal.Id)) { return TEXT("\u201C") + FString(Each.Quote).Replace(TEXT("{0}"), *RundeTekst::Grouped(Goal.Target)) + TEXT("\u201D"); }
	}
	return FString();
}

TArray<FHavenNote> HavenBoard::GetNotes(const FGoalFacts& Facts, const FGoalBook& Book, TConstArrayView<FName> Figures)
{
	TArray<FHavenNote> Notes;
	TArray<FName> Asking;
	for (const FGoal& Goal : GoalRules::GetGoals())
	{
		const FName Figure(Goal.From);
		if (!Goal.IsWish() || !Figures.Contains(Figure) || Asking.Contains(Figure)) { continue; }
		const FGoalStatus Status = GoalRules::GetStatus(Goal, Facts, Book);
		if (Status.State == EGoalState::Claimed) { continue; }
		Asking.Add(Figure);
		Notes.Add({ Status, GetQuote(Goal), Book.Before.Contains(FName(Goal.Id)) });
	}
	Notes.StableSort([](const FHavenNote& Left, const FHavenNote& Right) { return GetRank(Left) < GetRank(Right); });
	if (Notes.Num() > MaxNotes) { Notes.SetNum(MaxNotes); }
	return Notes;
}
