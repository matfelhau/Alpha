#include "StoryView.h"

#include "../Goals/GoalSim.h"

int32 FStoryChapterView::CountCleared() const
{
	int32 Count = 0;
	for (const FStoryRoundView& Round : Rounds) { Count += Round.IsCleared() ? 1 : 0; }
	return Count;
}

int32 FStoryChapterView::GetNext() const
{
	for (int32 Index = 0; Index < Rounds.Num(); ++Index) { if (Rounds[Index].bOpen && !Rounds[Index].IsCleared()) { return Index; } }
	return 0;
}

int32 FStoryChapterView::Move(int32 From, int32 Step) const
{
	const int32 Way = Step < 0 ? -1 : 1;
	for (int32 Index = From + Way; Rounds.IsValidIndex(Index); Index += Way) { if (Rounds[Index].bOpen) { return Index; } }
	return From;
}

FEndlessView FEndlessView::Make(const FGoalFacts& Facts)
{
	FEndlessView View;
	View.Best = Facts.LongestRun;
	for (const FGoal& Goal : GoalRules::GetGoals())
	{
		if (Goal.Measure == EGoalMeasure::LongestRun && !Goal.IsWish()) { View.Marks.Add({ Goal.Target, Goal.Starlight, Facts.LongestRun >= Goal.Target }); }
	}
	return View;
}

const FEndlessMark* FEndlessView::GetNext() const
{
	for (const FEndlessMark& Mark : Marks) { if (!Mark.bReached) { return &Mark; } }
	return nullptr;
}

float FEndlessView::GetFill() const
{
	int32 Before = 0;
	for (int32 Index = 0; Index < Marks.Num(); ++Index)
	{
		if (!Marks[Index].bReached) { return (Index + FMath::Clamp((Best - Before) / FMath::Max(1, Marks[Index].Seconds - Before), 0.f, 1.f)) / Marks.Num(); }
		Before = Marks[Index].Seconds;
	}
	return Marks.Num() > 0 ? 1.f : 0.f;
}
