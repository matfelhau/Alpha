#include "StoryBook.h"

int32 FStoryBook::GetStars(int32 Chapter, int32 Run) const
{
	const FStoryRun* Data = StoryData::FindRun(Chapter, Run);
	const FStoryRecord* Record = Data ? Runs.Find(FName(Data->Id)) : nullptr;
	return Record ? Record->Stars : 0;
}

float FStoryBook::GetBest(int32 Chapter, int32 Run) const
{
	const FStoryRun* Data = StoryData::FindRun(Chapter, Run);
	const FStoryRecord* Record = Data ? Runs.Find(FName(Data->Id)) : nullptr;
	return Record ? Record->Best : 0.f;
}

bool FStoryBook::IsOpen(int32 Chapter, int32 Run) const
{
	if (!StoryData::FindRun(Chapter, Run)) { return false; }
	if (IsCleared(Chapter, Run)) { return true; }
	return Run > 0 ? IsCleared(Chapter, Run - 1) : Chapter == 0 || IsChapterDone(Chapter - 1);
}

int32 FStoryBook::GetNextRun(int32 Chapter) const
{
	const FStoryChapter* Data = StoryData::FindChapter(Chapter);
	for (int32 Run = 0; Data && Run < Data->Runs.Num(); ++Run)
	{
		if (!IsCleared(Chapter, Run)) { return Run; }
	}
	return INDEX_NONE;
}

bool FStoryBook::IsChapterDone(int32 Chapter) const
{
	return StoryData::FindChapter(Chapter) && GetNextRun(Chapter) == INDEX_NONE;
}

int32 FStoryBook::GetCurrentChapter() const
{
	const int32 Last = StoryData::GetChapters().Num() - 1;
	for (int32 Chapter = 0; Chapter < Last; ++Chapter)
	{
		if (!IsChapterDone(Chapter)) { return Chapter; }
	}
	return Last;
}

int32 FStoryBook::CountStars(int32 Chapter) const
{
	const FStoryChapter* Data = StoryData::FindChapter(Chapter);
	int32 Count = 0;
	for (int32 Run = 0; Data && Run < Data->Runs.Num(); ++Run) { Count += StoryStars::Count(GetStars(Chapter, Run)); }
	return Count;
}

FStoryFinish FStoryBook::Finish(int32 Chapter, int32 Run, int32 Stars, float Seconds)
{
	FStoryFinish Result;
	const FStoryRun* Data = StoryData::FindRun(Chapter, Run);
	if (!Data || (Stars & StoryStars::Cleared) == 0) { return Result; }
	FStoryRecord& Record = Runs.FindOrAdd(FName(Data->Id));
	Result.NewStars = Stars & StoryStars::All & ~Record.Stars;
	Record.Stars |= Result.NewStars;
	if (Record.Best <= 0.f || Seconds < Record.Best) { Record.Best = Seconds; }

	const FStoryChapter& Whole = *StoryData::FindChapter(Chapter);
	const FName Id(Whole.Id);
	if (IsChapterDone(Chapter) && !Rewarded.Contains(Id))
	{
		Rewarded.Add(Id);
		Result.bChapterDone = true;
		Result.Starlight = Whole.Starlight;
	}
	return Result;
}

int32 FStoryBook::Merge(const FStoryBook& Other)
{
	for (const TPair<FName, FStoryRecord>& Entry : Other.Runs)
	{
		FStoryRecord& Record = Runs.FindOrAdd(Entry.Key);
		Record.Stars |= Entry.Value.Stars;
		if (Entry.Value.Best > 0.f && (Record.Best <= 0.f || Entry.Value.Best < Record.Best)) { Record.Best = Entry.Value.Best; }
	}
	int32 Twice = 0;
	for (const FStoryChapter& Chapter : StoryData::GetChapters())
	{
		const FName Id(Chapter.Id);
		if (Rewarded.Contains(Id) && Other.Rewarded.Contains(Id)) { Twice += Chapter.Starlight; }
	}
	for (const FName Id : Other.Rewarded) { Rewarded.AddUnique(Id); }
	return Twice;
}

void FStoryBook::Limit()
{
	for (TPair<FName, FStoryRecord>& Entry : Runs)
	{
		Entry.Value.Stars &= StoryStars::All;
		// Uten at runden er klart, finnes ingen andre stjerner.
		if ((Entry.Value.Stars & StoryStars::Cleared) == 0) { Entry.Value.Stars = 0; }
		if (!FMath::IsFinite(Entry.Value.Best) || Entry.Value.Best < 0.f) { Entry.Value.Best = 0.f; }
	}
}
