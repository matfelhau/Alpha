#include "StoryPages.h"

#include "../GameText.h"
#include "../Goals/GoalDrawing.h"
#include "../Home/HomePictures.h"
#include "../Home/SHomeSide.h"
#include "../HordeGameMode.h"
#include "../IldriPawn.h"
#include "../Meny/Figursider/FigurSider.h"
#include "../Meny/HudLag.h"
#include "../Meny/MenyActor.h"
#include "../Meny/MenyDeler.h"
#include "../Meny/MenyMelding.h"
#include "StoryDrawing.h"
#include "StorySource.h"
#include "StoryText.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

/** Sidene Play aapner: Story, kapitlet og Endless. Kapittelresultatet, og maalet mens runden er i gang. */
namespace
{
	using FOwner = TWeakObjectPtr<AMenyActor>;

	const FVector2D Whole(1920.0, 1080.0);

	/** Prepare kommer mellom valget og runden. */
	void OpenPrepare(const FOwner& Owner) { if (Owner.IsValid()) { Owner->OpenPage(FigurSider::Prepare); } }

	/** Tastene nederst paa sidene som dekker hele skjermen. */
	TSharedRef<SWidget> BuildHints(const TArray<MenyDeler::FHint>& Hints)
	{
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (const MenyDeler::FHint& Hint : Hints) { Row->AddSlot().AutoWidth().Padding(36.f, 0.f, 0.f, 0.f) [ MenyDeler::Hint(Hint.Key, Hint.Meaning) ]; }
		return Row;
	}

	TSharedRef<SWidget> BuildPlay(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		StoryDrawing::FPlayView View;
		View.Chapter = StorySource::GetChapter(&Menu);
		View.Best = StorySource::GetEndless(&Menu).Best;
		View.bEndlessOpen = StorySource::IsEndlessOpen(&Menu);
		// Huskes til neste gang siden aapnes.
		static int32 Last = 0;
		if (!View.bEndlessOpen) { Last = 0; }
		const TSharedRef<int32> Marked = MakeShared<int32>(Last);
		auto Open = [Owner, bOpen = View.bEndlessOpen](int32 Mode)
		{
			if (!Owner.IsValid() || (Mode == 1 && !bOpen)) { return; }
			Last = Mode;
			Owner->OpenPage(Mode == 1 ? StoryPages::Endless : StoryPages::Chapter);
		};
		return SNew(SHomeSide)
			.Keys([Marked, Open](const FKeyEvent& Event)
			{
				const FKey Key = Event.GetKey();
				if (HomeKeys::IsLeft(Key) || HomeKeys::IsUp(Key)) { *Marked = 0; return true; }
				if (HomeKeys::IsRight(Key) || HomeKeys::IsDown(Key)) { *Marked = 1; return true; }
				if (!HomeKeys::IsConfirm(Key)) { return false; }
				if (!Event.IsRepeat()) { Open(*Marked); }
				return true;
			})
			[
				MenyDeler::Frame(Menu, GameText::Play,
					SNew(SHomeFlate).Size(FVector2D(StoryDrawing::PlayWidth, StoryDrawing::PlayHeight))
						.Draw([View, Marked](const RundeTegning::FPen& Pen)
						{
							StoryDrawing::FPlayView Now = View;
							Now.Marked = *Marked;
							StoryDrawing::DrawPlay(Pen, Now, HomePictures::FindStory(TEXT("play_story")), HomePictures::FindStory(TEXT("play_endless")));
						})
						.Find(&StoryDrawing::FindPlay)
						.Press([Marked, Open](int32 Mode) { *Marked = Mode; Open(Mode); }),
					{ { GameText::KeysTabs, GameText::HintMove }, { GameText::KeyEnter, GameText::HintSelect } })
			];
	}

	/** Aapningen vises foran siden foerste gang, og en vilkaarlig tast hopper over den. */
	struct FChapterPage
	{
		FStoryChapterView View;
		int32 Marked = 0;
		bool bTitle = false;
		double Opened = 0.0;

		float GetTime() const { return static_cast<float>(FPlatformTime::Seconds() - Opened); }
		bool IsShowingTitle() const { return bTitle && GetTime() < StoryDrawing::TitleSeconds; }
	};

	TSharedRef<SWidget> BuildChapter(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		const TSharedRef<FChapterPage> Page = MakeShared<FChapterPage>();
		Page->View = StorySource::GetChapter(&Menu);
		Page->Marked = Page->View.GetNext();
		Page->Opened = FPlatformTime::Seconds();
		// En gang for hvert kapittel, og bare foer den foerste runden er klart.
		static int32 Shown = 0;
		Page->bTitle = Page->View.CountCleared() == 0 && Shown != Page->View.Number;
		Shown = Page->View.Number;

		auto Start = [Owner, Page]
		{
			if (!Owner.IsValid() || !Page->View.Rounds.IsValidIndex(Page->Marked) || !Page->View.Rounds[Page->Marked].bOpen) { return; }
			StorySource::ChooseRound(Owner.Get(), Page->Marked);
			OpenPrepare(Owner);
		};
		return SNew(SHomeSide)
			.Keys([Page, Start](const FKeyEvent& Event)
			{
				if (Page->IsShowingTitle())
				{
					if (!Event.IsRepeat()) { Page->bTitle = false; }
					return true;
				}
				const FKey Key = Event.GetKey();
				if (HomeKeys::IsUp(Key)) { Page->Marked = Page->View.Move(Page->Marked, -1); return true; }
				if (HomeKeys::IsDown(Key)) { Page->Marked = Page->View.Move(Page->Marked, 1); return true; }
				if (!HomeKeys::IsConfirm(Key)) { return false; }
				if (!Event.IsRepeat()) { Start(); }
				return true;
			})
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SHomeFlate).Size(Whole)
						.Draw([Page](const RundeTegning::FPen& Pen)
						{
							const FSlateBrush* Picture = HomePictures::FindStory(*FString::Printf(TEXT("chapter_%d"), Page->View.Number));
							if (Page->IsShowingTitle()) { StoryDrawing::DrawTitle(Pen, Page->View, Picture, Page->GetTime()); }
							else { StoryDrawing::DrawChapter(Pen, Page->View, Page->Marked, Picture, HomePictures::FindPortrait(Page->View.RewardId)); }
						})
						.Find([Page](const FVector2f& Place)
						{
							if (Page->IsShowingTitle()) { return StoryDrawing::StartPart; }
							const int32 Hit = StoryDrawing::FindChapter(Place, Page->View.Rounds.Num());
							return Page->View.Rounds.IsValidIndex(Hit) && !Page->View.Rounds[Hit].bOpen ? INDEX_NONE : Hit;
						})
						.Press([Page, Start](int32 Hit)
						{
							if (Page->IsShowingTitle()) { Page->bTitle = false; }
							else if (Hit == StoryDrawing::StartPart) { Start(); }
							else { Page->Marked = Hit; }
						})
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 100.f, 24.f)
				[
					SNew(SBox).Visibility_Lambda([Page] { return Page->IsShowingTitle() ? EVisibility::Hidden : EVisibility::SelfHitTestInvisible; })
					[
						BuildHints({ { GameText::KeysUpDown, GameText::HintMove }, { GameText::KeyEnter, StoryText::Start }, { GameText::KeyEscape, GameText::HintBack } })
					]
				]
			];
	}

	TSharedRef<SWidget> BuildEndless(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		const FEndlessView View = StorySource::GetEndless(&Menu);
		const TSharedRef<FSlateBrush> Starlight = GoalDrawing::MakeStarlight();
		// Skjermen kan vaere bredere enn 1920, og knappen staar fra hoeyre kant.
		const TSharedRef<float> Wide = MakeShared<float>(1920.f);
		auto Start = [Owner]
		{
			if (!Owner.IsValid()) { return; }
			StorySource::ChooseEndless(Owner.Get());
			OpenPrepare(Owner);
		};
		return SNew(SHomeSide)
			.Keys([Start](const FKeyEvent& Event)
			{
				if (!HomeKeys::IsConfirm(Event.GetKey())) { return false; }
				if (!Event.IsRepeat()) { Start(); }
				return true;
			})
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SHomeFlate).Size(Whole)
						.Draw([View, Starlight, Wide](const RundeTegning::FPen& Pen)
						{
							*Wide = Pen.W;
							StoryDrawing::DrawEndless(Pen, View, HomePictures::FindStory(TEXT("endless")), *Starlight);
						})
						.Find([Wide](const FVector2f& Place) { return StoryDrawing::IsOverEndlessStart(*Wide, Place) ? 0 : INDEX_NONE; })
						.Press([Start](int32) { Start(); })
				]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(64.f, 0.f, 0.f, 24.f)
				[
					BuildHints({ { GameText::KeyEnter, StoryText::Start }, { GameText::KeyEscape, GameText::HintBack } })
				]
			];
	}

	/** Maalet for runden, der Run Quests ellers staar. */
	class FRunGoalLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			View = Source.Ildri.IsAutopilot() || Source.GameMode.GetTraining() ? TOptional<FRunGoalView>() : StorySource::GetRunGoal(Source.GameMode);
		}
		virtual void Draw(const RundeTegning::FPen& Pen, const FRundeVisning&) const override
		{
			if (View.IsSet()) { StoryDrawing::DrawRunGoal(Pen, View.GetValue(), 230.f); }
		}

	private:
		TOptional<FRunGoalView> View;
	};
}

static const TMeldt<FMenySide> MeldtPlay(FMenySide{ .Id = StoryPages::Play, .Title = GameText::Play, .Build = &BuildPlay,
	.View = [](AMenyActor&) { return FMenyUtsnitt{ .bEmpty = true }; }, .bBeforeRun = true });
static const TMeldt<FMenySide> MeldtChapter(FMenySide{ .Id = StoryPages::Chapter, .Title = StoryText::Story, .Build = &BuildChapter,
	.View = [](AMenyActor&) { return FMenyUtsnitt{ .bEmpty = true }; } });
static const TMeldt<FMenySide> MeldtEndless(FMenySide{ .Id = StoryPages::Endless, .Title = StoryText::Endless, .Build = &BuildEndless,
	.View = [](AMenyActor&) { return FMenyUtsnitt{ .bEmpty = true }; } });
static const TMeldt<FRundeLag> MeldtGoal(FRundeLag{ .Id = TEXT("run-goal"), .Order = 41, .bQuiet = true, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FRunGoalLag>(); } });
