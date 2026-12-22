#include "HavenPages.h"

#include "../GameText.h"
#include "../Goals/GoalDrawing.h"
#include "../Home/HomeKeeper.h"
#include "../HordeRoster.h"
#include "../Meny/Figursider/FigurSider.h"
#include "../Meny/Figursider/SFigurside.h"
#include "../Meny/Figursider/SideTegning.h"
#include "../Meny/MenyActor.h"
#include "../Meny/MenyFigurer.h"
#include "../Meny/MenyMelding.h"
#include "../Meny/MenyStil.h"
#include "../Shop/HordeProgress.h"
#include "HavenHub.h"
#include "HavenKeeper.h"
#include "HavenLife.h"
#include "HavenSides.h"
#include "HavenTalk.h"
#include "HavenText.h"

// Her moeter sidene spillet: de faar tallene fra rekordene og maalene, og svarene gaar tilbake.

namespace
{
	using FOwner = TWeakObjectPtr<AMenyActor>;

	/** Det spilleren trykket paa sist, saa siden som aapnes vet hvem og hva den gjelder. */
	FName Subject;
	EHavenPlace Wanted = EHavenPlace::Workshop;
	/** Siden som styrer hvem som staar paa scenen. Svak, for widgeten eier den. */
	TWeakPtr<FHavenStageside> OpenStage;

	TSharedRef<SWidget> Show(const TSharedRef<FFigurside>& Page) { return SNew(SFigurside, Page); }

	/** Tom for en figur som ikke finnes. */
	FSidefigur ReadFigure(AMenyActor& Menu, FName Id)
	{
		FSidefigur Out;
		const TArray<FMenyFigur>& Figures = MenyFigurer::All();
		const int32 Index = Figures.IndexOfByPredicate([Id](const FMenyFigur& Each) { return Each.Id == Id; });
		if (Index == INDEX_NONE) { return Out; }
		Out.Id = Id;
		Out.Name = Figures[Index].Name;
		Out.bOwned = Figures[Index].bPlayable;
		Out.Tint = MenyStil::Gold();
		if (!Figures[Index].bUndecided)
		{
			const EHordeElement Element = MenyFigurer::GetElement(UHordeSelection::Get(&Menu), Index);
			Out.Element = MenyFigurer::GetElementName(Element);
			Out.Tint = MenyFigurer::GetTint(Element);
		}
		return Out;
	}

	TArray<FHavenNote> ReadNotes(const AMenyActor& Menu, const FHavenFacts& Facts)
	{
		const UHomeKeeper* Home = UHomeKeeper::Get(&Menu);
		return Home ? HavenBoard::GetNotes(Home->GetFacts(), Home->GetGoals(), Facts.Figures) : TArray<FHavenNote>();
	}

	int32 CountRewards(const AMenyActor& Menu, const FHavenFacts& Facts)
	{
		int32 Ready = 0;
		for (const FHavenNote& Note : ReadNotes(Menu, Facts)) { Ready += Note.Status.State == EGoalState::Ready ? 1 : 0; }
		return Ready;
	}

	void Close(const FOwner& Owner) { if (Owner.IsValid()) { Owner->Back(); } }

	void OpenPlace(const FOwner& Owner, EHavenPlace Place)
	{
		const UHavenKeeper* Keeper = UHavenKeeper::Get(Owner.Get());
		if (!Keeper) { return; }
		Wanted = Place;
		if (!HavenRules::IsOpen(Place, Keeper->GetFacts().Runs, Keeper->GetBook())) { Owner->OpenPage(HavenPages::Build); return; }
		switch (Place)
		{
		case EHavenPlace::Board: Owner->OpenPage(HavenPages::Board); return;
		case EHavenPlace::Trophies: Owner->OpenPage(HavenPages::Trophies); return;
		// Verkstedet er stativet som alt finnes.
		case EHavenPlace::Workshop: Owner->OpenPage(FigurSider::Weapons); return;
		case EHavenPlace::Library: Owner->OpenPage(HavenPages::Library); return;
		case EHavenPlace::Stage: Owner->OpenPage(HavenPages::Stage); return;
		default: return;
		}
	}

	TSharedRef<SWidget> BuildHub(AMenyActor& Menu)
	{
		FHavenHub::FView View;
		if (const UHavenKeeper* Keeper = UHavenKeeper::Get(&Menu))
		{
			const FHavenFacts Facts = Keeper->GetFacts();
			View.Runs = Facts.Runs;
			View.Book = Keeper->GetBook();
			View.Rewards = CountRewards(Menu, Facts);
			for (const FHavenVisitor& Each : HavenLife::GetHome(Facts, View.Book)) { View.Home.Add({ ReadFigure(Menu, Each.Figure), Each.Doing, HavenTalk::GetNew(Each.Figure, Facts, View.Book) != nullptr }); }
		}
		const FOwner Owner(&Menu);
		return Show(MakeShared<FHavenHub>(View, [Owner](EHavenPlace Place) { OpenPlace(Owner, Place); },
			[Owner](FName Figure)
			{
				Subject = Figure;
				if (Owner.IsValid()) { Owner->OpenPage(HavenPages::Talk); }
			}));
	}

	TSharedRef<SWidget> BuildChoice(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		const UHavenKeeper* Keeper = UHavenKeeper::Get(&Menu);
		return Show(MakeShared<FHavenBuild>(Keeper ? Keeper->GetFacts().Runs : 0, Keeper ? Keeper->GetBook() : FHavenBook(), Wanted,
			[Owner](EHavenPlace Place)
			{
				UHavenKeeper* Builder = UHavenKeeper::Get(Owner.Get());
				return Builder && Builder->Build(Place);
			},
			[Owner] { Close(Owner); }));
	}

	TSharedRef<SWidget> BuildTalk(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		const FHavenTalk* Talk = nullptr;
		FString Doing;
		if (const UHavenKeeper* Keeper = UHavenKeeper::Get(&Menu))
		{
			const FHavenFacts Facts = Keeper->GetFacts();
			Talk = HavenTalk::GetNew(Subject, Facts, Keeper->GetBook());
			for (const FHavenVisitor& Each : HavenLife::GetHome(Facts, Keeper->GetBook())) { if (Each.Figure == Subject) { Doing = Each.Doing; } }
		}
		return Show(MakeShared<FHavenTalkside>(ReadFigure(Menu, Subject), Talk, Doing,
			[Owner, Talk](int32 Choice)
			{
				if (UHavenKeeper* Listener = UHavenKeeper::Get(Owner.Get())) { Listener->Reply(*Talk, Choice); }
			},
			[Owner] { Close(Owner); }));
	}

	TSharedRef<SWidget> BuildTrophies(AMenyActor& Menu)
	{
		struct FBoss
		{
			EHordeKind Kind;
			const TCHAR* Name;
			const TCHAR* Icon;
		};
		static const FBoss Bosses[] = { { EHordeKind::Bellwether, GameText::Bellwether, TEXT("Bell") }, { EHordeKind::MotherLantern, GameText::MotherLantern, TEXT("Lantern") } };
		TArray<FHavenTrophy> Trophies;
		const UHordeProgress* Progress = UHordeProgress::Get(&Menu);
		for (const FBoss& Boss : Bosses)
		{
			FHavenTrophy& Trophy = Trophies.AddDefaulted_GetRef();
			Trophy.Name = Boss.Name;
			Trophy.Icon = Boss.Icon;
			Trophy.Picture = SideBilder::FindTrophy(RecordRules::GetKey(Boss.Kind));
			if (!Progress) { continue; }
			const FEnemyRecord& Record = Progress->GetRecords().GetEnemy(Boss.Kind);
			Trophy.Wins = Record.Kills;
			Trophy.Best = Record.Fastest;
			Trophy.bMet = Record.Met.GetTicks() != 0 || Record.Kills > 0 || Record.Losses > 0;
		}
		return Show(MakeShared<FHavenTrophies>(Trophies));
	}

	TSharedRef<SWidget> BuildBoard(AMenyActor& Menu)
	{
		const FOwner Owner(&Menu);
		return Show(MakeShared<FHavenBoardside>([Owner]
			{
				TArray<FHavenBoardside::FNote> Notes;
				const UHavenKeeper* Keeper = UHavenKeeper::Get(Owner.Get());
				if (!Keeper) { return Notes; }
				const FHavenFacts Facts = Keeper->GetFacts();
				for (const FHavenNote& Note : ReadNotes(*Owner, Facts))
				{
					const FName Wish(Note.Status.Goal->Id);
					const bool bThanks = HavenTalk::All().ContainsByPredicate([Wish](const FHavenTalk& Talk) { return Talk.Moment == EHavenMoment::Wish && Wish == FName(Talk.Goal); });
					Notes.Add({ Note, ReadFigure(*Owner, Note.GetFigure()), bThanks });
				}
				return Notes;
			},
			[Owner](const FHavenNote& Note)
			{
				UHomeKeeper* Home = UHomeKeeper::Get(Owner.Get());
				if (!Home) { return; }
				const FName Wish(Note.Status.Goal->Id);
				if (Note.Status.State == EGoalState::Ready) { Home->Claim(Wish); }
				// Det foerste oensket festes med en gang, saa det synes i neste runde.
				else if (!Note.bAccepted) { if (Home->Accept(Wish) && Home->GetGoals().Pinned.IsNone()) { Home->TogglePin(Wish); } }
				else { Home->TogglePin(Wish); }
			}, GoalDrawing::MakeStarlight()));
	}

	TSharedRef<SWidget> BuildLibrary(AMenyActor& Menu)
	{
		TArray<FHavenLibrary::FReader> Readers;
		if (const UHavenKeeper* Keeper = UHavenKeeper::Get(&Menu))
		{
			const FHavenFacts Facts = Keeper->GetFacts();
			for (const FName& Figure : Facts.Figures) { Readers.Add({ ReadFigure(Menu, Figure), Facts.RunsWith.FindRef(Figure) }); }
		}
		return Show(MakeShared<FHavenLibrary>(Readers));
	}

	TSharedRef<SWidget> BuildStage(AMenyActor& Menu)
	{
		TArray<FSidefigur> Figures;
		const UHavenKeeper* Keeper = UHavenKeeper::Get(&Menu);
		if (Keeper) { for (const FName& Figure : Keeper->GetFacts().Figures) { Figures.Add(ReadFigure(Menu, Figure)); } }
		// Lyric har scenen til spilleren velger noen andre.
		const int32 Lyric = Figures.IndexOfByPredicate([](const FSidefigur& Each) { return Each.Id == FName(TEXT("lyric")); });
		const TSharedRef<FHavenStageside> Page = MakeShared<FHavenStageside>(Figures, FMath::Max(0, Lyric));
		OpenStage = Page;
		return Show(Page);
	}

	/** De som er hjemme staar der selv, saa plassen i midten er deres. Se UHavenStage. */
	FMenyUtsnitt ViewHome(AMenyActor&)
	{
		FMenyUtsnitt View;
		View.Shot = FVector(1100.0, 0.0, 92.0);
		View.bEmpty = true;
		return View;
	}

	/** Tett paa den som snakker, til venstre for teksten. */
	FMenyUtsnitt ViewTalk(AMenyActor&)
	{
		FMenyUtsnitt View;
		View.Shot = FVector(400.0, -0.45, 118.0);
		View.Subject = Subject;
		return View;
	}

	FMenyUtsnitt ViewStage(AMenyActor&)
	{
		FMenyUtsnitt View;
		View.Shot = FVector(850.0, 0.0, 76.0);
		if (const TSharedPtr<FHavenStageside> Page = OpenStage.Pin()) { View.Subject = Page->GetPerformer(); }
		return View;
	}

	/** Teksten til hoeyre for Haven i hovedmenyen, naar noe venter der. */
	FString GetNote(AMenyActor& Menu)
	{
		// Leses hver rute, og rekordene er de samme saa lenge menyen er oppe. Derfor regnes det ut paa nytt bare naar noe er valgt eller hentet.
		static FString Line;
		static TWeakObjectPtr<const UHavenKeeper> Known;
		static int32 LastKey = INDEX_NONE;
		const UHavenKeeper* Keeper = UHavenKeeper::Get(&Menu);
		const UHomeKeeper* Home = UHomeKeeper::Get(&Menu);
		const UHordeProgress* Progress = UHordeProgress::Get(&Menu);
		if (!Keeper || !Home || !Progress) { return FString(); }
		const int32 Key = Progress->GetRecords().GetRuns() * 1000 + Home->GetGoals().Claimed.Num() * 10 + Keeper->GetBook().Built.Num();
		if (Known == Keeper && LastKey == Key) { return Line; }
		Known = Keeper;
		LastKey = Key;
		const FHavenFacts Facts = Keeper->GetFacts();
		Line = HavenRules::CountPending(Facts.Runs, Keeper->GetBook()) > 0 ? FString(HavenText::ChooseNow) : CountRewards(Menu, Facts) > 0 ? FString(HavenText::RewardReady) : FString();
		return Line;
	}

	/** Bildet av en side, aapnet fra hovedmenyen. */
	FMenyBilde Photo(const TCHAR* Name, FName Page, float Wait, TFunction<void(AMenyActor&)> Prepare = nullptr)
	{
		return FMenyBilde{ .Id = Name, .Wait = Wait, .Before = [Page, Prepare](AMenyActor& Menu)
			{
				if (Menu.GetFlow().GetSide() != EMenyside::Main)
				{
					if (Menu.GetFlow().GetDepth() > 0) { Menu.Back(); }
					return false;
				}
				if (Prepare) { Prepare(Menu); }
				Menu.OpenPage(HavenPages::Hub);
				if (Page != HavenPages::Hub) { Menu.OpenPage(Page); }
				return true;
			} };
	}

	void AcceptWishes(AMenyActor& Menu)
	{
		if (UHomeKeeper* Home = UHomeKeeper::Get(&Menu)) { Home->Accept(TEXT("WishJuniper1")); }
	}
}

bool HavenPages::IsHaven(FName Page)
{
	for (const FName& Each : { Hub, Build, Talk, Trophies, Board, Library, Stage }) { if (Page == Each) { return true; } }
	return false;
}

FName HavenPages::GetSubject() { return Subject; }

static const TMeldt<FMenySide> MeldtHub(FMenySide{ .Id = HavenPages::Hub, .Title = HavenText::Haven, .In = { EMenyside::Main }, .Order = 21, .Build = &BuildHub, .Note = &GetNote, .View = &ViewHome });
static const TMeldt<FMenySide> MeldtBuild(FMenySide{ .Id = HavenPages::Build, .Title = HavenText::Build, .Build = &BuildChoice, .View = &ViewHome });
static const TMeldt<FMenySide> MeldtTalk(FMenySide{ .Id = HavenPages::Talk, .Title = HavenText::Haven, .Build = &BuildTalk, .View = &ViewTalk });
static const TMeldt<FMenySide> MeldtTrophies(FMenySide{ .Id = HavenPages::Trophies, .Title = HavenText::GetName(EHavenPlace::Trophies), .Build = &BuildTrophies, .View = &ViewHome });
static const TMeldt<FMenySide> MeldtBoard(FMenySide{ .Id = HavenPages::Board, .Title = HavenText::GetName(EHavenPlace::Board), .Build = &BuildBoard, .View = &ViewHome });
static const TMeldt<FMenySide> MeldtLibrary(FMenySide{ .Id = HavenPages::Library, .Title = HavenText::GetName(EHavenPlace::Library), .Build = &BuildLibrary, .View = &ViewHome });
static const TMeldt<FMenySide> MeldtStage(FMenySide{ .Id = HavenPages::Stage, .Title = HavenText::GetName(EHavenPlace::Stage), .Build = &BuildStage, .View = &ViewStage });

// Forsiden tas bilde av uten dette, for den staar i hovedmenyen.
static const TMeldt<FMenyBilde> PhotoBuild(Photo(TEXT("40_haven_build"), HavenPages::Build, 2.f));
static const TMeldt<FMenyBilde> PhotoTalk(Photo(TEXT("41_haven_talk"), HavenPages::Talk, 4.f, [](AMenyActor&) { Subject = TEXT("juniper"); }));
static const TMeldt<FMenyBilde> PhotoTrophies(Photo(TEXT("42_haven_trophies"), HavenPages::Trophies, 2.f));
static const TMeldt<FMenyBilde> PhotoBoard(Photo(TEXT("43_haven_board"), HavenPages::Board, 2.f, &AcceptWishes));
static const TMeldt<FMenyBilde> PhotoLibrary(Photo(TEXT("44_haven_library"), HavenPages::Library, 2.f));
static const TMeldt<FMenyBilde> PhotoStage(Photo(TEXT("45_haven_stage"), HavenPages::Stage, 4.f));
