#include "NextGoal.h"

#include "GoalText.h"

TArray<FNextGoal> NextGoals::FromMilestones(TConstArrayView<FGoalStatus> Milestones)
{
	TArray<FNextGoal> Next;
	for (const FGoalStatus& Status : Milestones)
	{
		if (Status.State != EGoalState::Open) { continue; }
		FNextGoal Entry;
		Entry.Id = FName(Status.Goal->Id);
		Entry.Icon = GoalText::GetIcon(*Status.Goal);
		Entry.Name = GoalText::GetName(*Status.Goal);
		Entry.Count = GoalText::GetCount(*Status.Goal, Status.Value);
		Entry.Progress = Status.GetProgress();
		Next.Add(Entry);
	}
	return Next;
}

TArray<FNextGoal> NextGoals::Pick(TConstArrayView<FNextGoal> All, int32 Count)
{
	TArray<FNextGoal> Picked;
	for (const FNextGoal& Goal : All)
	{
		if (Goal.Progress >= 1.f) { continue; }
		int32 Place = Picked.Num();
		while (Place > 0 && Picked[Place - 1].Progress < Goal.Progress) { --Place; }
		if (Place >= Count) { continue; }
		Picked.Insert(Goal, Place);
		if (Picked.Num() > Count) { Picked.SetNum(Count); }
	}
	return Picked;
}
