#include "StoryView.h"

#include "../Goals/GoalSim.h"
#include "../Story/StoryBook.h"
#include "../Story/StorySim.h"
#include "StoryText.h"

namespace StoryViewPriv
{
	FName GetIcon(EStoryGoal Kind)
	{
		switch (Kind)
		{
		case EStoryGoal::Survive: return TEXT("Clock");
		case EStoryGoal::Reach: return TEXT("Flag");
		case EStoryGoal::Cut: return TEXT("Thread");
		default: return TEXT("Bell");
		}
	}

	FString GetThirdStar(const FStoryRun& Run) { return Run.Star == EStoryStar::Kills ? StoryText::Defeat(Run.StarKills) : StoryText::Under(Run.StarSeconds); }
}

FStoryChapterView FStoryChapterView::Make(const FStoryBook& Book, int32 Chapter)
{
	FStoryChapterView View;
	const FStoryChapter* Data = StoryData::FindChapter(Chapter);
	if (!Data) { return View; }
	View.Number = Chapter + 1;
	View.Title = Data->Name;
	for (const TCHAR* Line : Data->About) { if (*Line) { View.About.Add(Line); } }
	for (int32 Index = 0; Index < Data->Runs.Num(); ++Index)
	{
		const FStoryRun& Run = Data->Runs[Index];
		View.Rounds.Add({ Run.Name, Run.Goal, StoryViewPriv::GetIcon(Run.Kind), Book.GetStars(Chapter, Index), StoryViewPriv::GetThirdStar(Run), Book.IsOpen(Chapter, Index), Run.Minutes });
	}
	if (*Data->Figure) { View.RewardId = Data->Figure; }
	return View;
}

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

FStoryDoneView FStoryDoneView::Make(int32 Chapter, int32 Run, int32 RunStars, bool bChapterDone, int32 Earned)
{
	FStoryDoneView View;
	const FStoryChapter* Data = StoryData::FindChapter(Chapter);
	const FStoryRun* Round = StoryData::FindRun(Chapter, Run);
	if (!Data || !Round) { return View; }
	View.Number = Chapter + 1;
	View.Label = bChapterDone ? StoryText::ChapterDone(View.Number) : StoryText::ChapterTitle(View.Number, Data->Name);
	View.Title = bChapterDone ? Data->Ending : Round->Name;
	View.Stars = RunStars;
	View.ThirdStar = StoryViewPriv::GetThirdStar(*Round);
	View.Starlight = Earned;
	if (bChapterDone && *Data->Figure) { View.RewardId = Data->Figure; }
	return View;
}

FRunGoalView FRunGoalView::Make(const FStorySim& Sim)
{
	FRunGoalView View;
	const FStoryRun* Run = Sim.GetRun();
	if (!Run) { return View; }
	View.Name = Run->Name;
	View.Goal = Run->Goal;
	// Klokken sier det samme som antall minutter, og det finnes bare en boss.
	if (Run->Kind == EStoryGoal::Reach || Run->Kind == EStoryGoal::Cut)
	{
		View.Done = Sim.GetDone();
		View.Total = Sim.GetNeeded();
	}
	float Seconds = 0.f;
	if (!Sim.IsCleared() && Sim.GetTimeLeft(Seconds)) { View.Left = Seconds; }
	return View;
}
