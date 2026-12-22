#include "../Haven/HavenBoard.h"
#include "../Haven/HavenLife.h"
#include "../Haven/HavenPlan.h"
#include "../Haven/HavenHub.h"
#include "../Haven/HavenSides.h"
#include "../Haven/HavenSim.h"
#include "../Haven/HavenStore.h"
#include "../Haven/HavenTalk.h"
#include "../HordeRoster.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace HavenTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	TArray<FName> GetEveryone()
	{
		return { TEXT("aurora"), TEXT("lyric"), TEXT("juniper"), TEXT("tamsin"), TEXT("isolde"), TEXT("sable"), TEXT("clementine"), TEXT("odette"), TEXT("luna"), TEXT("vesper") };
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHavenLevelTest, "Hordespill.Haven.Nivaa", HavenTest::Flags)
bool FHavenLevelTest::RunTest(const FString&)
{
	TestTrue(TEXT("Fra start"), HavenRules::GetLevel(0) == 1 && HavenRules::GetLevel(-5) == 1);
	for (int32 Level = 1; Level <= HavenRules::MaxLevel; ++Level)
	{
		const int32 Needed = HavenRules::Runs[Level - 1];
		TestEqual(TEXT("Akkurat nok runder"), HavenRules::GetLevel(Needed), Level);
		if (Level == HavenRules::MaxLevel) { continue; }
		TestEqual(TEXT("Nytt nivaa begynner paa null"), HavenRules::GetProgress(Needed), 0.f);
		TestEqual(TEXT("Runder igjen"), HavenRules::GetRunsLeft(Needed), HavenRules::Runs[Level] - Needed);
		TestEqual(TEXT("En runde for lite"), HavenRules::GetLevel(HavenRules::Runs[Level] - 1), Level);
	}
	TestTrue(TEXT("Paa topp"), HavenRules::GetLevel(MAX_int32) == HavenRules::MaxLevel && HavenRules::GetProgress(5000) == 1.f && HavenRules::GetRunsLeft(5000) == 0);
	TestTrue(TEXT("Det neste er kjent"), HavenRules::GetNext(0) == EHavenPlace::Trophies);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHavenBuildTest, "Hordespill.Haven.VelgSted", HavenTest::Flags)
bool FHavenBuildTest::RunTest(const FString&)
{
	const TConstArrayView<EHavenPlace> Choices = HavenRules::GetChoices();
	const int32 First = HavenRules::Runs[HavenRules::FirstChoice - 1];
	const int32 Full = HavenRules::Runs[HavenRules::MaxLevel - 1];
	FHavenBook Book;
	TestTrue(TEXT("Tavlen staar der fra start"), HavenRules::IsOpen(EHavenPlace::Board, 0, Book));
	TestTrue(TEXT("Trofeene kommer paa nivaa to"), !HavenRules::IsOpen(EHavenPlace::Trophies, 0, Book) && HavenRules::IsOpen(EHavenPlace::Trophies, HavenRules::Runs[1], Book));
	TestFalse(TEXT("For tidlig"), HavenRules::Build(EHavenPlace::Stage, First - 1, Book));
	TestTrue(TEXT("Ingenting er endret"), Book.Built.Num() == 0);
	TestFalse(TEXT("Tavlen velges ikke"), HavenRules::Build(EHavenPlace::Board, Full, Book) || HavenRules::Build(EHavenPlace::Count, Full, Book));
	TestEqual(TEXT("Ett valg"), HavenRules::CountPending(First, Book), 1);
	TestTrue(TEXT("Spilleren velger hvilket som helst foerst"), HavenRules::Build(EHavenPlace::Stage, First, Book) && HavenRules::IsOpen(EHavenPlace::Stage, First, Book));
	TestFalse(TEXT("Bare ett om gangen"), HavenRules::Build(EHavenPlace::Library, First, Book));
	TestFalse(TEXT("Aldri to ganger"), HavenRules::Build(EHavenPlace::Stage, Full, Book));
	for (const EHavenPlace Place : Choices) { HavenRules::Build(Place, Full, Book); }
	TestTrue(TEXT("Alt kan bygges til slutt"), Book.Built.Num() == Choices.Num() && HavenRules::CountPending(Full, Book) == 0);

	// Et sted fra en nyere versjon skal ikke ta plassen til et vi kjenner.
	FHavenBook Newer;
	Newer.Built = { TEXT("greenhouse"), TEXT("greenhouse"), FName() };
	Newer.Limit();
	TestTrue(TEXT("Ukjente beholdes, og bare en gang"), Newer.Built.Num() == 1 && Newer.Built[0] == FName(TEXT("greenhouse")));
	TestEqual(TEXT("Valget er fortsatt der"), HavenRules::CountPending(First, Newer), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHavenHomeTest, "Hordespill.Haven.HvemErHjemme", HavenTest::Flags)
bool FHavenHomeTest::RunTest(const FString&)
{
	FHavenFacts Facts;
	const FHavenBook Empty;
	TestEqual(TEXT("Ingen figurer"), HavenLife::GetHome(Facts, Empty).Num(), 0);
	Facts.Figures = HavenTest::GetEveryone();
	TArray<FName> Seen;
	TMap<FName, FString> Last;
	for (Facts.Runs = 0; Facts.Runs < 20; ++Facts.Runs)
	{
		const TArray<FHavenVisitor> Home = HavenLife::GetHome(Facts, Empty);
		const TArray<FHavenVisitor> Again = HavenLife::GetHome(Facts, Empty);
		TestEqual(TEXT("Fullt hus"), Home.Num(), HavenLife::MaxHome);
		for (int32 Index = 0; Index < Home.Num(); ++Index)
		{
			const FHavenVisitor& Each = Home[Index];
			TestTrue(TEXT("Det samme til neste runde"), Each.Figure == Again[Index].Figure && FString(Each.Doing) == FString(Again[Index].Doing));
			TestTrue(TEXT("Ingen er ved et sted som ikke finnes"), Each.Place == EHavenPlace::Count);
			const FString* Before = Last.Find(Each.Figure);
			TestTrue(TEXT("Noe nytt etter hver runde"), !Before || *Before != FString(Each.Doing));
			Seen.AddUnique(Each.Figure);
		}
		Last = TMap<FName, FString>();
		for (const FHavenVisitor& Each : Home) { Last.Add(Each.Figure, FString(Each.Doing)); }
	}
	TestEqual(TEXT("Alle er innom"), Seen.Num(), Facts.Figures.Num());

	FHavenBook Built;
	Built.Built = { TEXT("stage"), TEXT("library"), TEXT("workshop") };
	bool bAtPlace = false;
	for (Facts.Runs = 0; Facts.Runs < 20; ++Facts.Runs)
	{
		for (const FHavenVisitor& Each : HavenLife::GetHome(Facts, Built)) { bAtPlace |= Each.Place != EHavenPlace::Count; }
	}
	TestTrue(TEXT("Stedene blir brukt"), bAtPlace);
	Facts.Figures = { TEXT("aurora"), TEXT("someone") };
	TestEqual(TEXT("En ukjent figur er ute"), HavenLife::GetHome(Facts, Built).Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHavenTalkTest, "Hordespill.Haven.Samtaler", HavenTest::Flags)
bool FHavenTalkTest::RunTest(const FString&)
{
	TArray<FName> Ids;
	for (const FHavenTalk& Talk : HavenTalk::All())
	{
		const FString TalkName(Talk.Id);
		TestFalse(TalkName + TEXT(" finnes en gang"), Ids.Contains(FName(Talk.Id)));
		Ids.Add(FName(Talk.Id));
		TestTrue(TalkName + TEXT(" har tekst"), FString(Talk.Line).Len() > 0);
		for (int32 Choice = 0; Choice < 2; ++Choice) { TestTrue(TalkName + TEXT(" har svar"), FString(Talk.Replies[Choice]).Len() > 0 && FString(Talk.Answers[Choice]).Len() > 0); }
		if (Talk.Moment != EHavenMoment::Wish) { continue; }
		const FGoal* Wish = GoalRules::Find(FName(Talk.Goal));
		TestTrue(TalkName + TEXT(" takker for sitt eget oenske"), Wish && FName(Wish->From) == FName(Talk.Figure));
	}
	FHavenFacts Facts;
	FHavenBook Book;
	for (const FName& Figure : HavenTest::GetEveryone())
	{
		const FHavenTalk* Hello = HavenTalk::GetNew(Figure, Facts, Book);
		TestTrue(Figure.ToString() + TEXT(" hilser foerst"), Hello && Hello->Moment == EHavenMoment::Always);
	}
	const FName Aurora(TEXT("aurora"));
	Facts.WinsByKind[static_cast<int32>(EHordeKind::Bellwether)] = 1;
	Facts.WinsByKind[static_cast<int32>(EHordeKind::Skitter)] = 500;
	TestEqual(TEXT("Bare bosser er seire"), Facts.GetWins(), 1);
	const FHavenTalk* Talk = HavenTalk::GetNew(Aurora, Facts, Book);
	TestTrue(TEXT("Hilsenen kommer foer bossen"), Talk && Talk->Moment == EHavenMoment::Always);
	if (!Talk) { return true; }
	TestFalse(TEXT("Ukjent svar"), HavenTalk::Reply(*Talk, 2, Book) || HavenTalk::Reply(*Talk, -1, Book));
	TestTrue(TEXT("Svart en gang"), HavenTalk::Reply(*Talk, 1, Book) && !HavenTalk::Reply(*Talk, 0, Book) && Book.Talks.FindRef(FName(Talk->Id)) == 1);
	Talk = HavenTalk::GetNew(Aurora, Facts, Book);
	TestTrue(TEXT("Bossen er et stort oeyeblikk"), Talk && Talk->Moment == EHavenMoment::BossWins);
	if (Talk) { HavenTalk::Reply(*Talk, 0, Book); }
	TestTrue(TEXT("Alt er sagt"), HavenTalk::GetNew(Aurora, Facts, Book) == nullptr);
	Facts.Claimed.Add(TEXT("WishAurora1"));
	Talk = HavenTalk::GetNew(Aurora, Facts, Book);
	TestTrue(TEXT("Takk for oensket"), Talk && Talk->Moment == EHavenMoment::Wish);
	if (Talk) { HavenTalk::Reply(*Talk, 0, Book); }
	Facts.RunsWith.Add(Aurora, 8);
	Talk = HavenTalk::GetNew(Aurora, Facts, Book);
	TestTrue(TEXT("Hun kjenner deg"), Talk && Talk->Moment == EHavenMoment::RunsWith);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHavenBoardTest, "Hordespill.Haven.Tavlen", HavenTest::Flags)
bool FHavenBoardTest::RunTest(const FString&)
{
	const TArray<FName> Everyone = HavenTest::GetEveryone();
	int32 Wishes = 0;
	for (const FGoal& Goal : GoalRules::GetGoals())
	{
		if (!Goal.IsWish()) { TestTrue(TEXT("Milestones staar ikke paa tavlen"), HavenBoard::GetQuote(Goal).IsEmpty()); continue; }
		++Wishes;
		const FString Quote = HavenBoard::GetQuote(Goal);
		TestTrue(FString(Goal.Id) + TEXT(" har tekst med tall"), Quote.Len() > 10 && !Quote.Contains(TEXT("{")));
		TestTrue(FString(Goal.Id) + TEXT(" har en figur vi kjenner"), Everyone.Contains(FName(Goal.From)));
	}
	TestTrue(TEXT("Nok til alle"), Wishes >= Everyone.Num());

	FGoalFacts Facts;
	Facts.Flowers = 900;
	FGoalBook Book;
	TestEqual(TEXT("Ingen er hjemme"), HavenBoard::GetNotes(Facts, Book, {}).Num(), 0);
	TArray<FHavenNote> Notes = HavenBoard::GetNotes(Facts, Book, Everyone);
	TestEqual(TEXT("Plass til tre"), Notes.Num(), HavenBoard::MaxNotes);
	for (const FHavenNote& Note : Notes) { TestTrue(TEXT("Nytt, og begynner paa null"), !Note.bAccepted && Note.Status.Value == 0 && Note.Status.State == EGoalState::Open); }

	const FName Juniper(TEXT("juniper"));
	const FGoal* Wish = GoalRules::Find(TEXT("WishJuniper1"));
	TestTrue(TEXT("Oensket finnes"), Wish != nullptr);
	if (!Wish) { return true; }
	GoalRules::Accept(*Wish, Facts, Book);
	Facts.Flowers += 320;
	Notes = HavenBoard::GetNotes(Facts, Book, Everyone);
	TestTrue(TEXT("Det som er tatt imot, staar foerst"), Notes[0].GetFigure() == Juniper && Notes[0].bAccepted && Notes[0].Status.Value == 320);
	Facts.Flowers += Wish->Target;
	Notes = HavenBoard::GetNotes(Facts, Book, Everyone);
	TestTrue(TEXT("Klart"), Notes[0].Status.State == EGoalState::Ready);
	GoalRules::Claim(FName(Wish->Id), Facts, Book);
	Notes = HavenBoard::GetNotes(Facts, Book, { &Juniper, 1 });
	TestTrue(TEXT("Hun har et til"), Notes.Num() == 1 && FName(Notes[0].Status.Goal->Id) == FName(TEXT("WishJuniper2")) && !Notes[0].bAccepted);
	for (const FGoal& Goal : GoalRules::GetGoals()) { Book.Claimed.AddUnique(FName(Goal.Id)); }
	TestEqual(TEXT("Tom tavle naar alt er gjort"), HavenBoard::GetNotes(Facts, Book, Everyone).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHavenPlanTest, "Hordespill.Haven.Hagen", HavenTest::Flags)
bool FHavenPlanTest::RunTest(const FString&)
{
	FHavenBook Book;
	int32 Before = 0;
	for (int32 Level = 1; Level <= HavenRules::MaxLevel; ++Level)
	{
		const int32 Num = HavenPlan::GetProps(Level, Book).Num();
		TestTrue(TEXT("Frodigere for hvert nivaa"), Num > Before);
		Before = Num;
	}
	for (const EHavenPlace Place : HavenRules::GetChoices())
	{
		Book.Built.Add(HavenRules::GetKey(Place));
		const int32 Num = HavenPlan::GetProps(HavenRules::MaxLevel, Book).Num();
		TestTrue(TEXT("Hvert sted synes i hagen"), Num > Before);
		Before = Num;
	}
	TestTrue(TEXT("Ikke for mye aa tegne"), Before < 200);
	for (const FHavenProp& Prop : HavenPlan::GetProps(HavenRules::MaxLevel, Book))
	{
		TestTrue(TEXT("Bak alle som er hjemme, saa ingen staar inni noe"), Prop.Place.X > 240.f && Prop.Scale > 0.f);
	}
	for (int32 Left = 0; Left < HavenPlan::NumSpots; ++Left)
	{
		for (int32 Right = Left + 1; Right < HavenPlan::NumSpots; ++Right) { TestTrue(TEXT("Plass mellom dem"), FVector2f::Distance(HavenPlan::GetSpot(Left), HavenPlan::GetSpot(Right)) > 70.f); }
	}
	TestTrue(TEXT("Plass til alle som er hjemme"), HavenPlan::NumSpots >= HavenLife::MaxHome);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHavenHubTest, "Hordespill.Haven.Forsiden", HavenTest::Flags)
bool FHavenHubTest::RunTest(const FString&)
{
	FHavenHub::FView View;
	FName Person;
	EHavenPlace Place = EHavenPlace::Count;
	auto Open = [&Place](EHavenPlace Pressed) { Place = Pressed; };
	auto Visit = [&Person](FName Pressed) { Person = Pressed; };
	FHavenHub Alone(View, Open, Visit);
	TestTrue(TEXT("Uten noen hjemme blir man ved stedene"), Alone.Key(ESidetast::Right) && !Alone.IsAtPeople());
	Alone.Key(ESidetast::Up);
	TestEqual(TEXT("Rundt"), Alone.GetMarked(), HavenRules::NumPlaces - 1);
	Alone.Key(ESidetast::Confirm);
	TestTrue(TEXT("Et laast sted aapnes ikke"), Place == EHavenPlace::Count);
	Alone.Key(ESidetast::Down);
	Alone.Key(ESidetast::Confirm);
	TestTrue(TEXT("Tavlen aapnes"), Place == EHavenPlace::Board);
	TestFalse(TEXT("Esc gaar tilbake av seg selv"), Alone.Key(ESidetast::Back));

	for (const TCHAR* Id : { TEXT("aurora"), TEXT("lyric") }) { View.Home.AddDefaulted_GetRef().Figure.Id = Id; }
	View.Runs = HavenRules::Runs[HavenRules::FirstChoice - 1];
	FHavenHub Full(View, Open, Visit);
	for (int32 Step = 0; Step < 4; ++Step) { Full.Key(ESidetast::Down); }
	Full.Key(ESidetast::Confirm);
	TestTrue(TEXT("Et sted som kan velges, aapner valget"), Place == EHavenPlace::Stage);
	Full.Key(ESidetast::Right);
	TestTrue(TEXT("Listen er kortere"), Full.IsAtPeople() && Full.GetMarked() == 1);
	Full.Key(ESidetast::Confirm);
	TestTrue(TEXT("Gaar bort til henne"), Person == FName(TEXT("lyric")));
	const TArray<FSidefelt> Fields = Full.GetFields();
	TestEqual(TEXT("Alt kan klikkes"), Fields.Num(), HavenRules::NumPlaces + 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHavenPagesTest, "Hordespill.Haven.Sidene", HavenTest::Flags)
bool FHavenPagesTest::RunTest(const FString&)
{
	const int32 Runs = HavenRules::Runs[HavenRules::MaxLevel - 1];
	FHavenBook Book;
	Book.Built = { HavenRules::GetKey(EHavenPlace::Library) };
	int32 Built = 0;
	bool bDone = false;
	bool bSaves = false;
	FHavenBuild Build(Runs, Book, EHavenPlace::Library, [&](EHavenPlace Place) { ++Built; TestTrue(TEXT("Aldri det som staar der"), Place != EHavenPlace::Library); return bSaves; }, [&] { bDone = true; });
	for (int32 Step = 0; Step < 5; ++Step) { Build.Key(ESidetast::Right); TestTrue(TEXT("Hopper over det som er bygget"), HavenRules::GetChoices()[Build.GetMarked()] != EHavenPlace::Library); }
	Build.Press({ FVector2f(0.f, 0.f), FVector2f(0.f, 0.f), 0, 0 });
	TestEqual(TEXT("Et trykk paa kortet bygger ikke"), Built, 0);
	Build.Key(ESidetast::Confirm);
	TestTrue(TEXT("Siden staar naar det ikke kunne lagres"), Built == 1 && !bDone);
	bSaves = true;
	Build.Key(ESidetast::Confirm);
	TestTrue(TEXT("Bygget"), bDone);

	int32 Reply = INDEX_NONE;
	int32 Replies = 0;
	bool bClosed = false;
	const FHavenTalk* Hello = HavenTalk::GetNew(TEXT("juniper"), FHavenFacts(), FHavenBook());
	FHavenTalkside Talk(FSidefigur(), Hello, FString(), [&](int32 Choice) { Reply = Choice; ++Replies; }, [&] { bClosed = true; });
	Talk.Key(ESidetast::Down);
	Talk.Key(ESidetast::Confirm);
	TestTrue(TEXT("Svaret er mitt"), Reply == 1 && Talk.GetChosen() == 1 && !bClosed);
	Talk.Key(ESidetast::Confirm);
	TestTrue(TEXT("Bare ett svar, og saa videre"), Replies == 1 && bClosed);
	bClosed = false;
	FHavenTalkside Quiet(FSidefigur(), nullptr, TEXT("Tuning. Again."), nullptr, [&] { bClosed = true; });
	Quiet.Key(ESidetast::Confirm);
	TestTrue(TEXT("Uten noe nytt kan man bare gaa"), bClosed && Quiet.GetFields().Num() == 1);

	FHavenStageside Empty({}, 0);
	Empty.Key(ESidetast::Right);
	TestTrue(TEXT("Tom scene"), Empty.GetPerformer().IsNone());
	TArray<FSidefigur> Figures;
	for (const FName& Id : HavenTest::GetEveryone()) { Figures.AddDefaulted_GetRef().Id = Id; }
	FHavenStageside Stage(Figures, 0);
	Stage.Key(ESidetast::Left);
	TestTrue(TEXT("Rundt"), Stage.GetPerformer() == Figures.Last().Id);

	FHavenLibrary Library({ { Figures[0], 0 }, { Figures[1], 30 } });
	Library.Key(ESidetast::Next);
	TestEqual(TEXT("Neste figur"), Library.GetShown(), 1);
	Library.Key(ESidetast::Next);
	TestEqual(TEXT("Rundt"), Library.GetShown(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHavenRosterTest, "Hordespill.Haven.AlleHoererHjemme", HavenTest::Flags)
bool FHavenRosterTest::RunTest(const FString&)
{
	FHavenFacts Facts;
	for (const FHordeCharacter& Character : UHordeRoster::Get().GetCharacters())
	{
		if (!UHordeRoster::IsPlayable(Character)) { continue; }
		Facts.Figures = { Character.Id };
		TestTrue(Character.Name + TEXT(" har noe aa gjoere hjemme"), HavenLife::GetHome(Facts, FHavenBook()).Num() == 1);
		TestTrue(Character.Name + TEXT(" har noe aa si"), HavenTalk::GetNew(Character.Id, Facts, FHavenBook()) != nullptr);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHavenStoreTest, "Hordespill.Haven.Lagring", HavenTest::Flags)
bool FHavenStoreTest::RunTest(const FString&)
{
	const FString Path = FPaths::CreateTempFilename(*(FPaths::ProjectIntermediateDir() / TEXT("Tester")), TEXT("Haven"), TEXT(".json"));
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
	TestTrue(TEXT("Mangler filen, er alt tomt"), HavenStore::Load(Path).Built.Num() == 0);
	FHavenBook Book;
	// Stedet og samtalen fra en nyere versjon skal vaere der naar man kommer tilbake til den.
	Book.Built = { TEXT("library"), TEXT("greenhouse") };
	Book.Talks.Add(TEXT("aurora.hello"), 1);
	Book.Talks.Add(TEXT("aurora.later"), 0);
	TestTrue(TEXT("Lagret"), HavenStore::Save(Path, Book) && HavenStore::Save(Path, Book));
	const FHavenBook Loaded = HavenStore::Load(Path);
	TestTrue(TEXT("Stedene, i samme rekkefoelge"), Loaded.Built == Book.Built);
	TestTrue(TEXT("Samtalene"), Loaded.Talks.Num() == 2 && Loaded.Talks.FindRef(TEXT("aurora.hello")) == 1 && Loaded.Talks.Contains(TEXT("aurora.later")));

	FHavenBook Kept = Book;
	TestFalse(TEXT("Oedelagt tekst"), HavenStore::Read(TEXT("{ \"built\": ["), Kept));
	TestTrue(TEXT("Ingenting er endret"), Kept.Built == Book.Built);
	TestTrue(TEXT("Et felt fra en nyere versjon stopper ikke lesingen"), HavenStore::Read(TEXT("{ \"built\": [\"stage\"], \"garden\": { \"beds\": 3 } }"), Kept) && Kept.Built.Num() == 1);
	AddExpectedError(TEXT("legges til side"), EAutomationExpectedErrorFlags::Contains, 0);
	FFileHelper::SaveStringToFile(TEXT("ikke json"), *Path);
	TestTrue(TEXT("Oedelagt fil gir tomt"), HavenStore::Load(Path).Built.Num() == 0);
	TestTrue(TEXT("Den oedelagte er tatt vare paa"), IFileManager::Get().FileExists(*(Path + TEXT(".unreadable"))));
	IFileManager::Get().Delete(*(Path + TEXT(".unreadable")));
	return true;
}

#endif
