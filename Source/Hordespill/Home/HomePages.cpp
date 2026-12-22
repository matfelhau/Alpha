#include "HomePages.h"

#include "../GameText.h"
#include "../HordeRoster.h"
#include "../Goals/GoalText.h"
#include "../Meny/MenyActor.h"
#include "../Meny/MenyDeler.h"
#include "../Meny/MenyFigurer.h"
#include "../Meny/MenyMelding.h"
#include "../Meny/MenyStil.h"
#include "../Meny/MenyVersjoner.h"
#include "../Meny/RundeVisning.h"
#include "../Meny/SMenyKnapp.h"
#include "../Shop/HordeProgress.h"
#include "HomeDrawing.h"
#include "HomeKeeper.h"
#include "HomePictures.h"
#include "HomeText.h"
#include "Profile.h"
#include "SHomeSide.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"

using namespace MenyStil;
using namespace MenyDeler;

namespace
{
	using FOwner = TWeakObjectPtr<AMenyActor>;

	// --- What's New ---

	TSharedRef<SWidget> BuildVersion(AMenyActor& Menu)
	{
		HomeDrawing::FVersionCard Card;
		if (MenyVersjoner::All().Num() > 0)
		{
			const FMenyVersjon& Newest = MenyVersjoner::All()[0];
			Card.Version = Newest.Version;
			Card.Title = Newest.Title;
			for (const FString& Change : Newest.Changes) { if (Card.Points.Num() < News::NumPoints) { Card.Points.Add(Change); } }
		}
		const FSlateBrush* Picture = HomePictures::FindVersion(Card.Version);
		const FVector2D Size(HomeDrawing::VersionWidth, HomeDrawing::GetVersionHeight(Picture != nullptr, Card.Points.Num()));
		const FOwner Owner(&Menu);
		auto Close = [Owner] { if (Owner.IsValid()) { Owner->Back(); } };
		return SNew(SHomeSide)
			.Keys([Close](const FKeyEvent& Event)
			{
				if (!HomeKeys::IsConfirm(Event.GetKey())) { return false; }
				if (!Event.IsRepeat()) { Close(); }
				return true;
			})
			[
				SNew(SOverlay)
				+ SOverlay::Slot() [ Veil(0.f, 0.f, 0.f, 0.62f) ]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
				[
					SNew(SOverlay)
					+ SOverlay::Slot() [ SNew(SHomeFlate).Size(Size).Draw([Card, Picture](const RundeTegning::FPen& Pen) { HomeDrawing::DrawVersion(Pen, Card, Picture); }) ]
					+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 40.f, 32.f)
					[
						SNew(SBox).WidthOverride(260.f).HeightOverride(64.f)
						[
							SNew(SMenyKnapp).Centered(true).Text(T(HomeText::Continue)).OnPress_Lambda(Close)
						]
					]
				]
			];
	}

	// --- Menu scene ---

	void ChooseScene(const FOwner& Owner, EMenuScene Scene)
	{
		UHomeKeeper* Keeper = UHomeKeeper::Get(Owner.Get());
		if (!Keeper) { return; }
		FHomeBook Home = Keeper->GetHome();
		Home.Scene = MenuScene::GetKey(Scene);
		Keeper->SetHome(Home);
	}

	EMenuScene GetScene(const FOwner& Owner)
	{
		const UHomeKeeper* Keeper = UHomeKeeper::Get(Owner.Get());
		return Keeper ? MenuScene::Find(Keeper->GetHome().Scene) : EMenuScene::Day;
	}

	TSharedRef<SWidget> BuildScenes(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		// Valget gjelder med en gang, saa selve menyen er forhaandsvisningen.
		return SNew(SHomeSide)
			.Keys([Owner](const FKeyEvent& Event)
			{
				const bool bLeft = HomeKeys::IsLeft(Event.GetKey());
				if (bLeft || HomeKeys::IsRight(Event.GetKey()))
				{
					if (!Event.IsRepeat()) { ChooseScene(Owner, MenuScene::Move(GetScene(Owner), bLeft ? -1 : 1)); }
					return true;
				}
				if (!HomeKeys::IsConfirm(Event.GetKey())) { return false; }
				if (!Event.IsRepeat() && Owner.IsValid()) { Owner->Back(); }
				return true;
			})
			[
				SNew(SOverlay)
				+ SOverlay::Slot() [ Veil(0.45f, 0.f, 0.75f, 0.f) ]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(130.f, 84.f, 0.f, 0.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight() [ Text(HomeText::Scene, Heading(48.f, 60), Cream()) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(2.f, 12.f, 0.f, 0.f) [ Rule(700.f, false) ]
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 0.f, 130.f)
				[
					SNew(SHomeFlate).Size(FVector2D(HomeDrawing::SceneWidth, HomeDrawing::SceneHeight))
					.Draw([Owner](const RundeTegning::FPen& Pen) { HomeDrawing::DrawScenes(Pen, GetScene(Owner)); })
					.Find([](const FVector2f& Place) { return HomeDrawing::FindScene(Place); })
					.Press([Owner](int32 Index) { ChooseScene(Owner, static_cast<EMenuScene>(Index)); })
				]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(130.f, 0.f, 0.f, 48.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth() [ Hint(GameText::KeysTabs, GameText::HintChange) ]
					+ SHorizontalBox::Slot().AutoWidth() [ Clickable(Hint(GameText::KeyEscape, GameText::Back), [Owner] { if (Owner.IsValid()) { Owner->Back(); } }) ]
				]
			];
	}

	// --- Profile ---

	/** Det siden viser. Regnes ut naar noe er endret. */
	struct FProfileSide
	{
		HomeDrawing::FProfile View;
		FName Favorite;
		/** Navnet mens det skrives. */
		FString Typed;
	};

	void ReadProfile(const FOwner& Owner, FProfileSide& Side)
	{
		const UHomeKeeper* Keeper = UHomeKeeper::Get(Owner.Get());
		const UHordeProgress* Progress = UHordeProgress::Get(Owner.Get());
		if (!Keeper || !Progress) { return; }
		const FHomeBook& Home = Keeper->GetHome();
		const FGoalBook& Goals = Keeper->GetGoals();
		const FGoalFacts Facts = Keeper->GetFacts();
		const FRecordBook& Records = Progress->GetRecords();
		TArray<Profile::FPlayed> Played;
		for (const FMenyFigur& Figure : MenyFigurer::All())
		{
			const FCharacterRecord* Record = Records.Characters.Find(Figure.Id);
			if (Record) { Played.Add({ Figure.Id, Record->Runs }); }
		}
		Side.Favorite = Profile::GetFavorite(Played);
		const FHordeCharacter* Favorite = UHordeRoster::Get().Find(Side.Favorite);

		HomeDrawing::FProfile& View = Side.View;
		const FPlayerTitle& Chosen = Profile::GetTitle(Home.Title, Facts, Goals);
		View.Name = View.bTyping ? Side.Typed : Profile::GetName(Home);
		View.Title = Chosen.Text;
		View.Favorite = Favorite ? Favorite->Name : FString();
		View.BestTime = RundeTekst::Clock(Facts.LongestRun);
		View.Runs = RundeTekst::Grouped(Facts.Runs);
		View.Bosses = RundeTekst::Grouped(Records.GetBosses());
		View.Titles.Reset();
		for (const FPlayerTitle& Title : Profile::GetTitles())
		{
			const FGoal* Goal = GoalRules::Find(Title.Goal);
			View.Titles.Add({ Goal ? GoalText::GetIcon(*Goal) : FName(TEXT("Flag")), Profile::IsUnlocked(Title, Facts, Goals), Title.Goal == Chosen.Goal });
		}
	}

	void ChangeHome(const FOwner& Owner, TFunctionRef<void(FHomeBook&)> Change)
	{
		UHomeKeeper* Keeper = UHomeKeeper::Get(Owner.Get());
		if (!Keeper) { return; }
		FHomeBook Home = Keeper->GetHome();
		Change(Home);
		Keeper->SetHome(Home);
	}

	/** Alle tastene hoerer til navnet mens det skrives. */
	bool TypeName(const FOwner& Owner, FProfileSide& Side, const FKeyEvent& Event)
	{
		const FKey Key = Event.GetKey();
		if (Key == EKeys::Enter || Key == EKeys::Escape)
		{
			if (Event.IsRepeat()) { return true; }
			Side.View.bTyping = false;
			if (Key == EKeys::Enter) { ChangeHome(Owner, [&Side](FHomeBook& Home) { Home.Name = Profile::CleanName(Side.Typed); }); }
		}
		else if (Key == EKeys::BackSpace) { Side.Typed.LeftChopInline(1); }
		else
		{
			const TCHAR Sign = static_cast<TCHAR>(Event.GetCharacter());
			if (Sign < TEXT(' ') || Side.Typed.Len() >= Profile::MaxName) { return true; }
			// Stor forbokstav i hvert ord, ellers som skrevet.
			const bool bLarge = Event.IsShiftDown() || Side.Typed.IsEmpty() || Side.Typed[Side.Typed.Len() - 1] == TEXT(' ');
			Side.Typed.AppendChar(bLarge ? FChar::ToUpper(Sign) : FChar::ToLower(Sign));
		}
		ReadProfile(Owner, Side);
		return true;
	}

	TSharedRef<SWidget> BuildProfile(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		const TSharedRef<FProfileSide> Side = MakeShared<FProfileSide>();
		ReadProfile(Owner, *Side);
		auto Turn = [Owner, Side](int32 Step)
		{
			ChangeHome(Owner, [&Owner, Step](FHomeBook& Home)
			{
				const UHomeKeeper* Keeper = UHomeKeeper::Get(Owner.Get());
				Home.Title = Profile::Move(Home.Title, Step, Keeper->GetFacts(), Keeper->GetGoals());
			});
			ReadProfile(Owner, *Side);
		};
		return SNew(SHomeSide)
			.Keys([Owner, Side, Turn](const FKeyEvent& Event)
			{
				if (Side->View.bTyping) { return TypeName(Owner, *Side, Event); }
				const FKey Key = Event.GetKey();
				const bool bLeft = HomeKeys::IsLeft(Key);
				if (bLeft || HomeKeys::IsRight(Key)) { Turn(bLeft ? -1 : 1); return true; }
				if (Event.IsRepeat()) { return false; }
				if (Key == EKeys::M || Key == EKeys::Gamepad_FaceButton_Top)
				{
					if (Owner.IsValid()) { Owner->OpenPage(HomePages::Scene); }
					return true;
				}
				if (Key != EKeys::N) { return false; }
				Side->Typed.Reset();
				Side->View.bTyping = true;
				ReadProfile(Owner, *Side);
				return true;
			})
			[
				Frame(Menu, HomeText::Profile,
					SNew(SHomeFlate).Size(FVector2D(HomeDrawing::ProfileWidth, HomeDrawing::ProfileHeight))
					.Draw([Side](const RundeTegning::FPen& Pen) { HomeDrawing::DrawProfile(Pen, Side->View, HomePictures::FindPortrait(Side->Favorite)); })
					.Find([Side](const FVector2f& Place)
					{
						const int32 Title = HomeDrawing::FindTitle(Place, Side->View.Titles.Num());
						return Side->View.Titles.IsValidIndex(Title) && Side->View.Titles[Title].bUnlocked ? Title : INDEX_NONE;
					})
					.Press([Owner, Side](int32 Title)
					{
						ChangeHome(Owner, [Title](FHomeBook& Home) { Home.Title = Profile::GetTitles()[Title].Goal; });
						ReadProfile(Owner, *Side);
					}),
					{ { GameText::KeysTabs, HomeText::HintTitle }, { HomeText::KeyName, HomeText::HintName }, { HomeText::KeyScene, HomeText::Scene } })
			];
	}

	FMenyUtsnitt GetEmpty(AMenyActor&)
	{
		FMenyUtsnitt View;
		View.bEmpty = true;
		return View;
	}

	/** Figuren i midten, saa lyset synes godt. */
	FMenyUtsnitt GetSceneView(AMenyActor&)
	{
		FMenyUtsnitt View;
		View.Shot = FVector(900.0, 0.0, 100.0);
		return View;
	}

	const TMeldt<FMenySide> VersionPage(FMenySide{ .Id = HomePages::WhatsNew, .Title = TEXT("What's new"), .Build = BuildVersion });
	const TMeldt<FMenySide> ProfilePage(FMenySide{ .Id = HomePages::Profile, .Title = HomeText::Profile, .In = { EMenyside::Main }, .Order = 28, .Build = BuildProfile, .View = GetEmpty });
	const TMeldt<FMenySide> ScenePage(FMenySide{ .Id = HomePages::Scene, .Title = HomeText::Scene, .Build = BuildScenes, .View = GetSceneView });

	/** Bilder av sidene som ikke har et eget valg i hovedmenyen. */
	FMenyBilde MakePhoto(FName Id, const FString& After, FName Page, TFunction<void(AMenyActor&)> Do = nullptr)
	{
		return FMenyBilde{ .Id = Id, .After = After, .Wait = 3.f, .Before = [Page, Do](AMenyActor& Menu)
			{
				const EMenyside Side = Menu.GetFlow().GetSide();
				if (Side != MenyMelding::GetSide(Page).Get(EMenyside::Title))
				{
					if (Side != EMenyside::Main) { Menu.Back(); return false; }
					Menu.OpenPage(Page);
				}
				if (Do) { Do(Menu); }
				return true;
			} };
	}

	const TMeldt<FMenyBilde> VersionPhoto(MakePhoto(TEXT("30_whats_new"), FString(), HomePages::WhatsNew));
	const TMeldt<FMenyBilde> SecretsPhoto(MakePhoto(TEXT("34_secrets"), FString(), News::Secrets));
	const TMeldt<FMenyBilde> DayPhoto(MakePhoto(TEXT("31_scene_day"), FString(), HomePages::Scene, [](AMenyActor& Menu) { ChooseScene(FOwner(&Menu), EMenuScene::Day); }));
	const TMeldt<FMenyBilde> EveningPhoto(MakePhoto(TEXT("32_scene_evening"), FString(), HomePages::Scene, [](AMenyActor& Menu) { ChooseScene(FOwner(&Menu), EMenuScene::Evening); }));
	const TMeldt<FMenyBilde> NightPhoto(MakePhoto(TEXT("33_scene_night"), FString(), HomePages::Scene, [](AMenyActor& Menu) { ChooseScene(FOwner(&Menu), EMenuScene::Night); }));

	// --- Loading Screen ---

	const TMeldt<FMenyTillegg> LoadingPart(FMenyTillegg{ .Id = TEXT("loading"), .Side = EMenyside::Entering, .Build = [](AMenyActor& Menu) -> TSharedRef<SWidget>
		{
			// Et nytt tips hver gang.
			static int32 Tip = FMath::Rand();
			const int32 Figure = MenyFigurer::GetSelected(&Menu);
			const FMenyFigur& Each = MenyFigurer::All()[Figure];
			const EHordeElement Element = MenyFigurer::GetElement(UHordeSelection::Get(&Menu), Figure);
			HomeDrawing::FLoading View;
			View.Name = Each.Name;
			View.Element = Each.bUndecided ? FString() : MenyFigurer::GetElementName(Element);
			View.Tint = MenyFigurer::GetTint(Element);
			View.Tip = HomeText::GetTip(Each.Id, Tip++);
			View.bFigureShown = TMeldt<FMenyTillegg>::All().ContainsByPredicate([](const FMenyTillegg& Part) { return Part.Id == FName(TEXT("entrance")); });
			const FSlateBrush* Portrait = HomePictures::FindPortrait(Each.Id);
			return SNew(SHomeFlate).Draw([Owner = FOwner(&Menu), View, Portrait](const RundeTegning::FPen& Pen) mutable
			{
				if (Owner.IsValid()) { View.Progress = Owner->GetEnterProgress(); }
				HomeDrawing::DrawLoading(Pen, View, Portrait);
			});
		} });
}
