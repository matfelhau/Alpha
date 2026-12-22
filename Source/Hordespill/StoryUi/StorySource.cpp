#include "StorySource.h"

#include "../Goals/GoalSim.h"
#include "../Home/HomeKeeper.h"
#include "../HordeGameMode.h"
#include "../HordeRoster.h"
#include "../Meny/MenyFigurer.h"
#include "../Shop/HordeProgress.h"
#include "StoryText.h"

namespace StorySourcePriv
{
	/** Valgt paa kartet, eller 0. */
	int32 ChosenNumber = 0;

	FStoryBook GetBook(const UObject* World)
	{
		const UHordeProgress* Progress = UHordeProgress::Get(World);
		return Progress ? Progress->GetStory() : FStoryBook();
	}

	FStoryChapterView MakeChapter(const FStoryBook& Book, int32 Chapter)
	{
		FStoryChapterView View = FStoryChapterView::Make(Book, Chapter);
		if (const FHordeCharacter* Reward = UHordeRoster::Get().Find(View.RewardId))
		{
			View.RewardName = Reward->Name;
			View.RewardElement = MenyFigurer::GetElementName(Reward->Element);
			View.RewardTint = MenyFigurer::GetTint(Reward->Element);
		}
		return View;
	}
}

FStoryChapterView StorySource::GetChapter(const UObject* World)
{
	const FStoryBook Book = StorySourcePriv::GetBook(World);
	return StorySourcePriv::MakeChapter(Book, Book.GetCurrentChapter());
}

FStoryChapterView StorySource::GetChosenChapter(const UObject* World)
{
	const FStoryBook Book = StorySourcePriv::GetBook(World);
	const int32 Chosen = StorySourcePriv::ChosenNumber - 1;
	return StorySourcePriv::MakeChapter(Book, Book.IsOpen(Chosen, 0) ? Chosen : Book.GetCurrentChapter());
}

void StorySource::ShowChapter(int32 Number) { StorySourcePriv::ChosenNumber = Number; }

FStoryMapView StorySource::GetMap(const UObject* World) { return FStoryMapView::Make(StorySourcePriv::GetBook(World)); }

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

FRushView StorySource::GetRush(const UObject* World)
{
	const UHordeProgress* Progress = UHordeProgress::Get(World);
	return Progress ? FRushView::Make(Progress->GetRushBosses(), Progress->GetRecords().Rush) : FRushView();
}

bool StorySource::IsRushOpen(const UObject* World)
{
	const UHordeProgress* Progress = UHordeProgress::Get(World);
	return Progress && Progress->IsRushOpen();
}

bool StorySource::ChooseRush(const UObject* World)
{
	AHordeGameMode* GameMode = AHordeGameMode::Get(World);
	return GameMode && IsRushOpen(World) && GameMode->SetBossRush();
}

TOptional<FRushDoneView> StorySource::GetRushDone(const UObject* World)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(World);
	const UHordeProgress* Progress = UHordeProgress::Get(World);
	if (!GameMode || !Progress || GameMode->GetRushResult().Times.Num() == 0) { return {}; }
	return FRushDoneView::Make(GameMode->GetRushResult(), Progress->GetLastReward() + Progress->GetLastBonus());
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
