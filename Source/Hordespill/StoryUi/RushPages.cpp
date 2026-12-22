#include "../GameText.h"
#include "../Goals/GoalDrawing.h"
#include "../Home/SHomeSide.h"
#include "../Meny/Figursider/FigurSider.h"
#include "../Meny/Figursider/SideTegning.h"
#include "../Meny/MenyActor.h"
#include "../Meny/MenyDeler.h"
#include "../Meny/MenyMelding.h"
#include "RushDrawing.h"
#include "StoryDrawing.h"
#include "StoryPages.h"
#include "StorySource.h"
#include "StoryText.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

/** Boss Rush: siden mellom Play og Prepare, og resultatet. Panelet i runden er sammen med maalet i StoryPages.cpp. */
namespace RushPagesPriv
{
	using FOwner = TWeakObjectPtr<AMenyActor>;

	const FVector2D Screen(1920.0, 1080.0);

	/** Skjermen gaar til eller fra svart. Et valg av runde som gjoeres da, blir borte. */
	bool IsBusy(const FOwner& Owner) { return !Owner.IsValid() || Owner->GetCurtain() > 0.f; }

	TSharedRef<SWidget> BuildKeys(const TArray<MenyDeler::FHint>& Hints)
	{
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		for (const MenyDeler::FHint& Hint : Hints) { Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 36.f, 0.f) [ MenyDeler::Hint(Hint.Key, Hint.Meaning) ]; }
		return Row;
	}

	TSharedRef<SWidget> BuildRush(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		const FRushView View = StorySource::GetRush(&Menu);
		// Skjermen kan vaere bredere enn 1920, og knappen staar fra hoeyre kant.
		const TSharedRef<float> Wide = MakeShared<float>(1920.f);
		auto Start = [Owner]
		{
			if (!IsBusy(Owner) && StorySource::ChooseRush(Owner.Get())) { Owner->OpenPage(FigurSider::Prepare); }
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
					SNew(SHomeFlate).Size(Screen)
						.Draw([View, Wide](const RundeTegning::FPen& Pen)
						{
							*Wide = Pen.W;
							RushDrawing::DrawPage(Pen, View, &SideBilder::FindEnemy);
						})
						.Find([Wide](const FVector2f& Place) { return RushDrawing::IsOverStart(*Wide, Place) ? 0 : INDEX_NONE; })
						.Press([Start](int32) { Start(); })
				]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(100.f, 0.f, 0.f, 24.f)
				[
					BuildKeys({ { GameText::KeyEnter, StoryText::Start }, { GameText::KeyEscape, GameText::Back } })
				]
			];
	}

	TSharedRef<SWidget> BuildRushDone(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		const TSharedRef<FRushDoneView> View = MakeShared<FRushDoneView>(StorySource::GetRushDone(&Menu).Get(FRushDoneView()));
		const TSharedRef<FSlateBrush> Starlight = GoalDrawing::MakeStarlight();
		const TSharedRef<int32> Marked = MakeShared<int32>(0);
		const double Opened = FPlatformTime::Seconds();
		auto Leave = [Owner](int32 Choice) { if (Owner.IsValid()) { Owner->LeaveRun(Choice == 0 ? StoryPages::Rush : FName()); } };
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
					SNew(SHomeFlate).Size(Screen)
						.Draw([View, Starlight, Marked, Opened](const RundeTegning::FPen& Pen)
						{
							RushDrawing::DrawDone(Pen, *View, *Marked, &SideBilder::FindEnemy, *Starlight, static_cast<float>(FPlatformTime::Seconds() - Opened));
						})
						.Find(&StoryDrawing::FindDone)
						.Press([Marked, Leave](int32 Choice) { *Marked = Choice; Leave(Choice); })
				]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(100.f, 0.f, 0.f, 24.f)
				[
					// Esc gaar tilbake til det vanlige resultatet.
					BuildKeys({ { GameText::KeysTabs, GameText::HintMove }, { GameText::KeyEnter, GameText::Select }, { GameText::KeyEscape, GameText::Run::Details } })
				]
			];
	}

	const TMeldt<FMenySide> MeldtRush(FMenySide{ .Id = StoryPages::Rush, .Title = StoryText::BossRush, .Build = &BuildRush, .View = [](AMenyActor&)
		{
			FMenyUtsnitt View;
			View.bEmpty = true;
			return View;
		} });
	const TMeldt<FMenySide> MeldtRushDone(FMenySide{ .Id = StoryPages::RushDone, .Title = StoryText::BossRush, .Build = &BuildRushDone });
	const TMeldt<FMenyBilde> PhotoRush(FMenyBilde{ .Id = TEXT("46_boss_rush"), .Wait = 3.f, .Before = [](AMenyActor& Menu)
		{
			const EMenyside Now = Menu.GetFlow().GetSide();
			if (Now == MenyMelding::GetSide(StoryPages::Rush).Get(EMenyside::Title)) { return true; }
			if (Now != EMenyside::Main) { Menu.Back(); }
			else { Menu.OpenPage(StoryPages::Rush); }
			return false;
		} });
}
