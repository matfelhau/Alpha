#include "StoryTalk.h"

#include "../HordeGameMode.h"
#include "../Meny/MenyActor.h"
#include "../Meny/Samtale.h"
#include "../Shop/HordeProgress.h"

namespace
{
	/** Runden samtalen sist ble vist foer. */
	FName LastTold;

	TArray<FReplikk> MakeLines(AMenyActor& Menu, const TArray<FStoryLine>& Lines)
	{
		TArray<FReplikk> Out;
		for (const FStoryLine& Line : Lines)
		{
			FReplikk& Added = Out.AddDefaulted_GetRef();
			Added.Figure = Samtale::ReadFigure(Menu, FName(Line.Speaker));
			Added.Text = Line.Text;
		}
		return Out;
	}
}

void StoryTalk::Start(AMenyActor& Menu)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(&Menu);
	const FStoryRun* Run = GameMode ? GameMode->GetChosenStory() : nullptr;
	const UHordeProgress* Progress = UHordeProgress::Get(&Menu);
	const bool bCleared = Run && Progress && Progress->GetStory().IsCleared(GameMode->GetChosenChapter(), GameMode->GetChosenRun());
	if (Run && !bCleared && LastTold != FName(Run->Id))
	{
		Samtale::FAnswers Answers;
		Answers.OnDone = [Owner = TWeakObjectPtr<AMenyActor>(&Menu)](bool) { if (Owner.IsValid()) { Owner->StartRun(); } };
		if (Samtale::Open(Menu, MakeLines(Menu, Run->Before), Answers))
		{
			LastTold = FName(Run->Id);
			return;
		}
	}
	Menu.StartRun();
}

bool StoryTalk::Finish(AMenyActor& Menu, TFunction<void()> Done)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(&Menu);
	if (!GameMode) { return false; }
	const FStoryResult& Result = GameMode->GetStoryResult();
	const FStoryRun* Run = StoryData::FindRun(Result.Chapter, Result.Run);
	if (!Run || (Result.Finish.NewStars & StoryStars::Cleared) == 0) { return false; }
	Samtale::FAnswers Answers;
	Answers.OnDone = [Done](bool) { if (Done) { Done(); } };
	return Samtale::Open(Menu, MakeLines(Menu, Run->After), Answers);
}
