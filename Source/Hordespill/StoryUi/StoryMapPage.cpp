#include "../GameText.h"
#include "../Home/HomePictures.h"
#include "../Home/SHomeSide.h"
#include "../Meny/MenyActor.h"
#include "../Meny/MenyDeler.h"
#include "../Meny/MenyMelding.h"
#include "StoryMap.h"
#include "StoryPages.h"
#include "StorySource.h"
#include "StoryText.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

/** Kartet over historien, mellom Play og kapitlet. */
namespace StoryMapPagePriv
{
	const FSlateBrush* FindPicture(int32 Number)
	{
		const FSlateBrush* Place = HomePictures::FindStory(*FString::Printf(TEXT("place_%d"), Number));
		return Place ? Place : HomePictures::FindStory(*FString::Printf(TEXT("chapter_%d"), Number));
	}

	TSharedRef<SWidget> BuildMap(AMenyActor& Menu)
	{
		const TWeakObjectPtr<AMenyActor> Owner(&Menu);
		const FStoryMapView View = StorySource::GetMap(&Menu);
		const int32 Count = View.Places.Num();
		// Fra kapitlet kommer man tilbake til stedet man valgte.
		const TSharedRef<int32> Marked = MakeShared<int32>(FMath::Clamp(StorySource::GetChosenChapter(&Menu).Number - 1, 0, Count - 1));
		// Skjermen kan vaere bredere enn 1920, og stedene staar midt paa.
		const TSharedRef<float> Wide = MakeShared<float>(1920.f);
		auto Open = [Owner, View](int32 Place)
		{
			if (!Owner.IsValid() || !View.IsOpen(Place)) { return; }
			StorySource::ShowChapter(View.Places[Place].Number);
			Owner->OpenPage(StoryPages::Chapter);
		};
		return SNew(SHomeSide)
			.Keys([Marked, Count, Open](const FKeyEvent& Event)
			{
				const FKey Key = Event.GetKey();
				const int32 Across = HomeKeys::IsRight(Key) ? 1 : HomeKeys::IsLeft(Key) ? -1 : 0;
				const int32 Down = HomeKeys::IsDown(Key) ? 1 : HomeKeys::IsUp(Key) ? -1 : 0;
				if (Across != 0 || Down != 0) { *Marked = StoryMap::Move(*Marked, Across, Down, Count); return true; }
				if (!HomeKeys::IsConfirm(Key)) { return false; }
				if (!Event.IsRepeat()) { Open(*Marked); }
				return true;
			})
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SHomeFlate).Size(FVector2D(1920.0, 1080.0))
						.Draw([View, Marked, Wide](const RundeTegning::FPen& Pen)
						{
							*Wide = Pen.W;
							const float Glow = 0.5f + 0.5f * FMath::Sin(static_cast<float>(FMath::Fmod(FPlatformTime::Seconds(), 1000.0)) * 2.2f);
							StoryMap::Draw(Pen, View, *Marked, HomePictures::FindStory(TEXT("map")), &FindPicture, Glow);
						})
						.Find([Count, Marked, Wide](const FVector2f& Place) { return StoryMap::Find(Place, Count, *Marked, *Wide); })
						// Et sted som er laast, blir bare markert, saa linjen under sier hvorfor.
						.Press([Marked, Open](int32 Place) { *Marked = Place; Open(Place); })
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 100.f, 24.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth() [ MenyDeler::Hint(GameText::KeysTabs, GameText::HintMove) ]
					+ SHorizontalBox::Slot().AutoWidth().Padding(36.f, 0.f, 0.f, 0.f) [ MenyDeler::Hint(GameText::KeyEnter, StoryText::OpenChapter) ]
					+ SHorizontalBox::Slot().AutoWidth().Padding(36.f, 0.f, 0.f, 0.f) [ MenyDeler::Hint(GameText::KeyEscape, GameText::Back) ]
				]
			];
	}

	const TMeldt<FMenySide> MeldtMapPage(FMenySide{ .Id = StoryPages::Map, .Title = StoryText::Story, .Build = &BuildMap,
		.View = [](AMenyActor&) { FMenyUtsnitt View; View.bEmpty = true; return View; } });
	const TMeldt<FMenyBilde> PhotoMap(FMenyBilde{ .Id = TEXT("45_map"), .Wait = 3.f, .Before = [](AMenyActor& Menu)
		{
			const EMenyside Side = Menu.GetFlow().GetSide();
			if (Side == MenyMelding::GetSide(StoryPages::Map).Get(EMenyside::Title)) { return true; }
			if (Side != EMenyside::Main) { Menu.Back(); }
			else { Menu.OpenPage(StoryPages::Map); }
			return false;
		} });
}
