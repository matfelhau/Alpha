#include "StorySource.h"

#include "../Goals/GoalSim.h"
#include "../Home/HomeKeeper.h"
#include "../HordeGameMode.h"
#include "../HordeRoster.h"
#include "../Meny/MenyFigurer.h"
#include "../Shop/HordeProgress.h"
#include "StoryText.h"

FStoryChapterView StorySource::GetChapter(const UObject* World)
{
	const UHordeProgress* Progress = UHordeProgress::Get(World);
	const FStoryBook Book = Progress ? Progress->GetStory() : FStoryBook();
	FStoryChapterView View = FStoryChapterView::Make(Book, Book.GetCurrentChapter());
	if (const FHordeCharacter* Reward = UHordeRoster::Get().Find(View.RewardId))
	{
		View.RewardName = Reward->Name;
		View.RewardElement = MenyFigurer::GetElementName(Reward->Element);
		View.RewardTint = MenyFigurer::GetTint(Reward->Element);
	}
	return View;
}

FEndlessView StorySource::GetEndless(const UObject* World)
{
	const UHomeKeeper* Keeper = UHomeKeeper::Get(World);
	return FEndlessView::Make(Keeper ? Keeper->GetFacts() : FGoalFacts());
}

bool StorySource::IsEndlessOpen(const UObject* World)
{
	const UHordeProgress* Progress = UHordeProgress::Get(World);
	// Runder i historien teller ikke som beste tid, saa rekorden er fra en runde uten slutt.
	return !Progress || Progress->GetStory().IsEndlessOpen(Progress->GetRecords().Longest.Seconds > 0.f);
}

bool StorySource::ChooseRound(const UObject* World, int32 Number, int32 Round)
{
	AHordeGameMode* GameMode = AHordeGameMode::Get(World);
	return GameMode && GameMode->SetStory(Number - 1, Round);
}

bool StorySource::ChooseEndless(const UObject* World)
{
	AHordeGameMode* GameMode = AHordeGameMode::Get(World);
	if (GameMode) { GameMode->EndStory(); }
	return GameMode != nullptr;
}

TOptional<FStoryDoneView> StorySource::GetDone(const UObject* World)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(World);
	const UHordeProgress* Progress = UHordeProgress::Get(World);
	if (!GameMode || !Progress || !GameMode->GetStoryResult().bCleared) { return {}; }
	const FStoryResult& Result = GameMode->GetStoryResult();
	FStoryDoneView View = FStoryDoneView::Make(Result.Chapter, Result.Run, Result.Stars, Result.Finish.bChapterDone,
		Progress->GetLastReward() + Progress->GetLastBonus() + Result.Finish.Starlight);
	if (!Result.Finish.bChapterDone) { return View; }
	// Den som har en beste tid, hadde Endless fra foer.
	if (Result.Chapter == 0 && Progress->GetRecords().Longest.Seconds <= 0.f) { View.Unlocked = StoryText::Endless; }
	const FHordeCharacter* Reward = Result.Gift.IsSet() ? UHordeRoster::Get().Find(View.RewardId) : nullptr;
	if (Reward)
	{
		View.RewardName = Reward->Name;
		View.RewardTint = MenyFigurer::GetTint(Reward->Element);
		View.bAlreadyOwned = !Result.Gift->bNew;
	}
	else { View.RewardId = FName(); }
	return View;
}
