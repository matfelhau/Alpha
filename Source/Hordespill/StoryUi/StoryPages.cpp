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
#include "../Meny/RundePil.h"
#include "../Meny/SRegelPanel.h"
#include "../Story/StorySim.h"
#include "../Story/StoryTalk.h"
#include "RushDrawing.h"
#include "StoryDrawing.h"
#include "StorySource.h"
#include "StoryText.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

/** Sidene Play aapner: Story, kapitlet og Endless. Kapittelresultatet, og maalet mens runden er i gang. */
namespace StoryPagesPriv
{
	using FOwner = TWeakObjectPtr<AMenyActor>;

	const FVector2D Whole(1920.0, 1080.0);

	/** Skjermen gaar til eller fra svart. Et valg av runde som gjoeres da, blir borte. */
	bool IsBusy(const FOwner& Owner) { return !Owner.IsValid() || Owner->GetCurtain() > 0.f; }

	FMenyUtsnitt LookEmpty(AMenyActor&)
	{
		FMenyUtsnitt View;
		View.bEmpty = true;
		return View;
	}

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
		View.RushBest = StorySource::GetRush(&Menu).Best;
		View.bRushOpen = StorySource::IsRushOpen(&Menu);
		struct FMode
		{
			FName Page;
			bool bOpen;
		};
		const TArray<FMode> Modes = { { StoryPages::Map, true }, { StoryPages::Endless, View.bEndlessOpen }, { StoryPages::Rush, View.bRushOpen }, { StoryPages::Training, true } };
		// Huskes til neste gang siden aapnes.
		static int32 Last = 0;
		if (!Modes[Last].bOpen) { Last = 0; }
		const TSharedRef<int32> Marked = MakeShared<int32>(Last);
		auto Open = [Owner, Modes](int32 Mode)
		{
			if (!Owner.IsValid() || !Modes.IsValidIndex(Mode) || !Modes[Mode].bOpen) { return; }
			Last = Mode;
			Owner->OpenPage(Modes[Mode].Page);
		};
		return SNew(SHomeSide)
			.Keys([Marked, Open](const FKeyEvent& Event)
			{
				const FKey Key = Event.GetKey();
				const int32 Across = HomeKeys::IsRight(Key) ? 1 : HomeKeys::IsLeft(Key) ? -1 : 0;
				const int32 Down = HomeKeys::IsDown(Key) ? 1 : HomeKeys::IsUp(Key) ? -1 : 0;
				if (Across != 0 || Down != 0) { *Marked = StoryDrawing::MovePlay(*Marked, Across, Down); return true; }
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
							StoryDrawing::DrawPlay(Pen, Now, { HomePictures::FindStory(TEXT("play_story")), HomePictures::FindStory(TEXT("play_endless")), HomePictures::FindStory(TEXT("play_rush")), HomePictures::FindStory(TEXT("play_training")) });
						})
						.Find(&StoryDrawing::FindPlay)
						.Press([Marked, Open](int32 Mode) { *Marked = Mode; Open(Mode); }),
					{ { GameText::KeysTabs, GameText::HintMove }, { GameText::KeyEnter, GameText::Select } })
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
		Page->View = StorySource::GetChosenChapter(&Menu);
		Page->Marked = Page->View.GetNext();
		Page->Opened = FPlatformTime::Seconds();
		// En gang for hvert kapittel, og bare foer den foerste runden er klart.
		static int32 Shown = 0;
		Page->bTitle = Page->View.CountCleared() == 0 && Shown != Page->View.Number;
		Shown = Page->View.Number;

		auto Start = [Owner, Page]
		{
			if (IsBusy(Owner) || !Page->View.Rounds.IsValidIndex(Page->Marked) || !Page->View.Rounds[Page->Marked].bOpen) { return; }
			// Prepare kommer mellom valget og runden.
			if (StorySource::ChooseRound(Owner.Get(), Page->View.Number, Page->Marked)) { Owner->OpenPage(FigurSider::Prepare); }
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
						BuildHints({ { GameText::KeysUpDown, GameText::HintMove }, { GameText::KeyEnter, StoryText::Start }, { GameText::KeyEscape, GameText::Back } })
					]
				]
			];
	}

	TSharedRef<SWidget> BuildEndless(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		FEndlessView View = StorySource::GetEndless(&Menu);
		View.bRules = true;
		const TSharedRef<SRegelPanel> Rules = SNew(SRegelPanel, &Menu).Width(StoryDrawing::RulesWidth).RowHeight(StoryDrawing::RulesRowHeight);
		const TSharedRef<FSlateBrush> Starlight = GoalDrawing::MakeStarlight();
		// Skjermen kan vaere bredere enn 1920, og knappen staar fra hoeyre kant.
		const TSharedRef<float> Wide = MakeShared<float>(1920.f);
		auto Start = [Owner]
		{
			if (!IsBusy(Owner) && StorySource::ChooseEndless(Owner.Get())) { Owner->OpenPage(FigurSider::Prepare); }
		};
		return SNew(SHomeSide)
			.Keys([Start, Rules](const FKeyEvent& Event)
			{
				const FKey Key = Event.GetKey();
				const int32 Step = HomeKeys::IsDown(Key) ? 1 : HomeKeys::IsUp(Key) ? -1 : 0;
				if (Step != 0)
				{
					// Start staar under reglene, og er markert naar ingen av dem er det.
					if (Rules->IsMarked()) { Rules->Move(Step); }
					else { Rules->Enter(Step < 0); }
					return true;
				}
				if (!HomeKeys::IsConfirm(Key)) { return false; }
				if (Event.IsRepeat()) { return true; }
				if (Rules->IsMarked()) { Rules->Toggle(); }
				else { Start(); }
				return true;
			})
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SHomeFlate).Size(Whole)
						.Draw([View, Starlight, Wide, Rules](const RundeTegning::FPen& Pen)
						{
							*Wide = Pen.W;
							FEndlessView Now = View;
							Now.bStartMarked = !Rules->IsMarked();
							StoryDrawing::DrawEndless(Pen, Now, HomePictures::FindStory(TEXT("endless")), *Starlight);
						})
						.Find([Wide](const FVector2f& Place) { return StoryDrawing::IsOverEndlessStart(*Wide, Place) ? 0 : INDEX_NONE; })
						.Press([Start](int32) { Start(); })
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0.f, StoryDrawing::RulesTop, StoryDrawing::RulesRight, 0.f) [ Rules ]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(64.f, 0.f, 0.f, 24.f)
				[
					BuildHints({ { GameText::KeysUpDown, GameText::HintMove }, { GameText::KeyEnter, GameText::Select }, { GameText::KeyEscape, GameText::Back } })
				]
			];
	}

	/** Resultatet av runden er vist. Settes tilbake av neste runde. */
	bool bDoneShown = false;

	TSharedRef<SWidget> BuildDone(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		const TSharedRef<FStoryDoneView> View = MakeShared<FStoryDoneView>(StorySource::GetDone(&Menu).Get(FStoryDoneView()));
		const TSharedRef<FSlateBrush> Starlight = GoalDrawing::MakeStarlight();
		const TSharedRef<int32> Marked = MakeShared<int32>(0);
		const double Opened = FPlatformTime::Seconds();
		auto Leave = [Owner](int32 Choice)
		{
			if (!Owner.IsValid()) { return; }
			// Var kapitlet ferdig, gaar Continue til det neste.
			StorySource::ShowChapter(0);
			Owner->LeaveRun(Choice == 0 ? StoryPages::Chapter : FName());
		};
		return SNew(SHomeSide)
			.Keys([Marked, Leave](const FKeyEvent& Event)
			{
				const FKey Key = Event.GetKey();
				if (HomeKeys::IsLeft(Key)) { *Marked = 0; return true; }
				if (HomeKeys::IsRight(Key)) { *Marked = 1; return true; }
				if (!HomeKeys::IsConfirm(Key)) { return false; }
				if (!Event.IsRepeat()) { Leave(*Marked); }
				return true;
			})
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SHomeFlate).Size(Whole)
						.Draw([View, Starlight, Marked, Opened](const RundeTegning::FPen& Pen)
						{
							StoryDrawing::DrawDone(Pen, *View, *Marked, HomePictures::FindStory(*FString::Printf(TEXT("chapter_%d"), View->Number)), HomePictures::FindPortrait(View->RewardId),
								*Starlight, static_cast<float>(FPlatformTime::Seconds() - Opened));
						})
						.Find(&StoryDrawing::FindDone)
						.Press([Marked, Leave](int32 Choice) { *Marked = Choice; Leave(Choice); })
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 100.f, 24.f)
				[
					// Esc gaar tilbake til det vanlige resultatet.
					BuildHints({ { GameText::KeysTabs, GameText::HintMove }, { GameText::KeyEnter, GameText::Select }, { GameText::KeyEscape, GameText::Run::Details } })
				]
			];
	}

	/** Ligger paa resultatet og aapner samtalen og siden over, en gang, naar runden hoerte til historien eller var Boss Rush. */
	class SStoryDoneOpener : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SStoryDoneOpener) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, AMenyActor* InOwner)
		{
			Owner = InOwner;
			SetVisibility(EVisibility::HitTestInvisible);
			if (!bDoneShown && !AMenyActor::IsPhotographing() && (StorySource::GetDone(InOwner).IsSet() || StorySource::GetRushDone(InOwner).IsSet())) { RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SStoryDoneOpener::Open)); }
		}

	private:
		EActiveTimerReturnType Open(double, float)
		{
			if (bDoneShown || !Owner.IsValid()) { return EActiveTimerReturnType::Stop; }
			// OpenPage gjoer ingenting foer hun har falt og skjermen er lys igjen.
			if (!Owner->IsResultReady() || IsBusy(Owner) || Owner->GetFlow().GetSide() != EMenyside::Result) { return EActiveTimerReturnType::Continue; }
			bDoneShown = true;
			const FName PageId = StorySource::GetRushDone(Owner.Get()).IsSet() ? StoryPages::RushDone : StoryPages::Done;
			auto ShowDone = [Menu = Owner, PageId] { if (Menu.IsValid()) { Menu->OpenPage(PageId); } };
			if (!StoryTalk::Finish(*Owner, ShowDone)) { ShowDone(); }
			return EActiveTimerReturnType::Stop;
		}

		FOwner Owner;
	};

	/** Maalet for runden, eller tidene i Boss Rush, over der Run Quests ellers staar. Og skiltet ved ringen. */
	class FRunGoalLag : public IRundeLag
	{
	public:
		virtual void Read(const FRundeLagKilde& Source) override
		{
			const FRushSim* Rush = Source.GameMode.GetRush();
			bRush = Rush != nullptr;
			if (Rush)
			{
				if (Rush->GetState() == ERushState::Running) { bDoneShown = false; }
				RushView = FRushRunView::Make(*Rush);
			}
			const FStorySim* Sim = Source.GameMode.GetStory();
			bShown = Sim != nullptr;
			bSign = false;
			if (!Sim) { return; }
			if (Sim->GetState() == EStoryState::Running) { bDoneShown = false; }
			View = FRunGoalView::Make(*Sim);
			const TArray<FStoryPlace>& Places = Sim->GetPlaces();
			if (Sim->IsCleared() || !Places.IsValidIndex(Sim->GetNextPlace())) { return; }
			const FVector2f& Spot = Places[Sim->GetNextPlace()].Position;
			bSign = Source.GetPlace(FVector(Spot.X, Spot.Y, Source.Ildri.GetActorLocation().Z), Sign) && RundePil::IsSeen(Sign);
		}

		virtual void Draw(const RundeTegning::FPen& Pen, const FRundeVisning&) const override
		{
			if (bRush) { RushDrawing::DrawRun(Pen, RushView, StoryDrawing::GoalTop); }
			if (!bShown) { return; }
			StoryDrawing::DrawRunGoal(Pen, View, StoryDrawing::GoalTop);
			if (bSign) { StoryDrawing::DrawStayHere(Pen, FVector2f(Sign.X * Pen.W, Sign.Y * Pen.H + 90.f)); }
		}

	private:
		FRunGoalView View;
		FRushRunView RushView;
		bool bRush = false;
		/** 0..1 paa skjermen. */
		FVector2f Sign = FVector2f::ZeroVector;
		bool bShown = false;
		bool bSign = false;
	};

	/** Siden aapnes fra hovedmenyen. */
	FMenyBilde MakePhoto(const TCHAR* Name, FName PageId)
	{
		return FMenyBilde{ .Id = Name, .Wait = 3.f, .Before = [PageId](AMenyActor& Menu)
			{
				const EMenyside Side = Menu.GetFlow().GetSide();
				if (Side == MenyMelding::GetSide(PageId).Get(EMenyside::Title)) { return true; }
				if (Side != EMenyside::Main) { Menu.Back(); }
				else { Menu.OpenPage(PageId); }
				return false;
			} };
	}

	const TMeldt<FMenySide> MeldtPlayModes(FMenySide{ .Id = StoryPages::Play, .Title = GameText::Play, .Build = &BuildPlay, .View = &LookEmpty, .bBeforeRun = true });
	const TMeldt<FMenySide> MeldtChapterPage(FMenySide{ .Id = StoryPages::Chapter, .Title = StoryText::Story, .Build = &BuildChapter, .View = &LookEmpty });
	const TMeldt<FMenySide> MeldtEndlessPage(FMenySide{ .Id = StoryPages::Endless, .Title = StoryText::Endless, .Build = &BuildEndless, .View = &LookEmpty });
	const TMeldt<FMenySide> MeldtDonePage(FMenySide{ .Id = StoryPages::Done, .Title = StoryText::Story, .Build = &BuildDone });
	const TMeldt<FMenyTillegg> MeldtDoneOpener(FMenyTillegg{ .Id = TEXT("story-done-opener"), .Side = EMenyside::Result, .Build = [](AMenyActor& Menu) -> TSharedRef<SWidget> { return SNew(SStoryDoneOpener, &Menu); } });
	const TMeldt<FRundeLag> MeldtRunGoal(FRundeLag{ .Id = TEXT("run-goal"), .Order = 41, .Place = EHudDel::Quest, .Make = []() -> TSharedRef<IRundeLag> { return MakeShared<FRunGoalLag>(); } });

	// Det foerste bildet viser aapningen av kapitlet, og det neste selve siden.
	const TMeldt<FMenyBilde> PhotoPlayModes(MakePhoto(TEXT("40_play"), StoryPages::Play));
	const TMeldt<FMenyBilde> PhotoChapterTitle(MakePhoto(TEXT("41_chapter_title"), StoryPages::Chapter));
	const TMeldt<FMenyBilde> PhotoEndlessPage(MakePhoto(TEXT("42_endless"), StoryPages::Endless));
	const TMeldt<FMenyBilde> PhotoTraining(MakePhoto(TEXT("44_training"), StoryPages::Training));
	const TMeldt<FMenyBilde> PhotoChapterPage(MakePhoto(TEXT("43_chapter"), StoryPages::Chapter));
}
