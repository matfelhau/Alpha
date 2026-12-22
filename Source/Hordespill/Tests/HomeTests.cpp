#include "../Home/FirstSteps.h"
#include "../Home/HomeBook.h"
#include "../Home/HomeText.h"
#include "../Home/MenuScene.h"
#include "../Home/News.h"
#include "../Home/Profile.h"
#include "../Home/MainPlaces.h"
#include "../Home/TeamSpots.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace HomeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHomeNewsTest, "Hordespill.Hjem.Prikker", HomeTest::Flags)
bool FHomeNewsTest::RunTest(const FString&)
{
	const FName Goals(TEXT("milestones")), Figures(TEXT("characters"));
	TArray<FNewsItem> Items = { { Figures, TEXT("character.lyric") }, { Goals, TEXT("goal.Kills1") } };
	FHomeBook Book;
	TestTrue(TEXT("Foerste gang"), News::Start(Book, Items));
	TestEqual(TEXT("Ingenting har prikk foerste gang"), News::Count(Book, Items, Figures) + News::Count(Book, Items, Goals), 0);
	TestFalse(TEXT("Bare en gang"), News::Start(Book, Items));
	Items.Add({ Figures, TEXT("character.odette") });
	Items.Add({ Goals, TEXT("goal.Time1") });
	TestEqual(TEXT("Ny figur"), News::Count(Book, Items, Figures), 1);
	TestTrue(TEXT("Sett"), News::MarkSeen(Book, Items, Figures));
	TestEqual(TEXT("Prikken er borte"), News::Count(Book, Items, Figures), 0);
	TestEqual(TEXT("De andre sidene beholder sine"), News::Count(Book, Items, Goals), 1);
	TestFalse(TEXT("Ingenting nytt aa lagre"), News::MarkSeen(Book, Items, Figures));

	for (int32 Index = 0; Index < News::MaxSeen + 50; ++Index) { Book.Seen.Add(FName(*FString::Printf(TEXT("x%d"), Index))); }
	Book.Limit();
	TestEqual(TEXT("Listen vokser ikke for alltid"), Book.Seen.Num(), News::MaxSeen);
	TestTrue(TEXT("De nyeste beholdes"), Book.Seen.Last() == FName(*FString::Printf(TEXT("x%d"), News::MaxSeen + 49)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHomeVersionTest, "Hordespill.Hjem.NyVersjon", HomeTest::Flags)
bool FHomeVersionTest::RunTest(const FString&)
{
	TestTrue(TEXT("Neste"), News::IsNewer(TEXT("v8"), TEXT("v7")));
	TestTrue(TEXT("Tosifret"), News::IsNewer(TEXT("v10"), TEXT("v9")));
	TestTrue(TEXT("Retting"), News::IsNewer(TEXT("v7.1"), TEXT("v7")) && !News::IsNewer(TEXT("v7.1"), TEXT("v8")));
	TestFalse(TEXT("Samme"), News::IsNewer(TEXT("v7"), TEXT("v7")));
	FHomeBook Book;
	TestFalse(TEXT("En ny spiller slipper"), News::ShouldShowVersion(Book, TEXT("v8"), false));
	TestTrue(TEXT("Den som har spilt foer kortet fantes"), News::ShouldShowVersion(Book, TEXT("v8"), true));
	Book.Version = TEXT("v8");
	TestFalse(TEXT("Bare en gang"), News::ShouldShowVersion(Book, TEXT("v8"), true));
	TestFalse(TEXT("Ikke naar man gaar tilbake"), News::ShouldShowVersion(Book, TEXT("v7"), true));
	TestTrue(TEXT("Neste oppdatering"), News::ShouldShowVersion(Book, TEXT("v9"), true));
	TestFalse(TEXT("Uten versjonslogg"), News::ShouldShowVersion(Book, FString(), true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHomeStepsTest, "Hordespill.Hjem.FoersteSteg", HomeTest::Flags)
bool FHomeStepsTest::RunTest(const FString&)
{
	constexpr float Frame = 0.1f;
	FFirstStepsInput Input;
	Input.bHasAbility = true;
	FFirstSteps Steps;
	Steps.Start(0);
	auto Wait = [&](float Seconds) { for (float Time = 0.f; Time < Seconds; Time += Frame) { Steps.Update(Frame, Input); } };
	Wait(1.f);
	TestTrue(TEXT("Gaa rundt kommer foerst"), Steps.GetStep() == EFirstStep::Move && Steps.GetShown() == 1.f && !Steps.IsStepDone());
	TestTrue(TEXT("1 av 4"), Steps.GetNumber() == 1 && Steps.GetTotal() == 4);
	Wait(30.f);
	TestTrue(TEXT("Venter til det er gjort"), Steps.GetStep() == EFirstStep::Move);
	Input.Moved = FFirstSteps::MoveDistance;
	TestTrue(TEXT("Gjort"), Steps.Update(Frame, Input));
	TestFalse(TEXT("Meldes en gang"), Steps.Update(Frame, Input));
	TestTrue(TEXT("Haken vises"), Steps.IsStepDone());
	// Spilleren plukker opp EXP foer hintet kommer.
	Input.Exp = 3;
	Wait(FFirstSteps::DoneSeconds + FFirstSteps::GapSeconds + 1.f);
	TestTrue(TEXT("Det som alt er gjort, hoppes over"), Steps.GetStep() == EFirstStep::PickCard);
	Input.Cards = 1;
	Input.Abilities = 1;
	Wait(10.f);
	TestTrue(TEXT("Ferdig"), Steps.IsFinished());
	TestTrue(TEXT("Alt er gjort"), Steps.GetStep() == EFirstStep::Count && Steps.GetShown() == 0.f);

	const int32 Saved = Steps.GetDone();
	Input = FFirstStepsInput();
	Input.bHasAbility = true;
	Steps.Start(Saved);
	Wait(5.f);
	TestTrue(TEXT("Kommer aldri igjen"), Steps.GetStep() == EFirstStep::Count);

	Input.bHasAbility = false;
	Steps.Start(7);
	Wait(5.f);
	TestTrue(TEXT("Uten evner er det bare tre"), Steps.GetStep() == EFirstStep::Count && Steps.GetTotal() == 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHomeProfileTest, "Hordespill.Hjem.Profil", HomeTest::Flags)
bool FHomeProfileTest::RunTest(const FString&)
{
	const FString Default(HomeText::DefaultName);
	TestTrue(TEXT("Tomt navn"), Profile::CleanName(TEXT("  \t ")) == Default);
	TestTrue(TEXT("Mellomrom ryddes"), Profile::CleanName(TEXT("  Moss \n  Fox ")) == FString(TEXT("Moss Fox")));
	TestEqual(TEXT("Ikke for langt"), Profile::CleanName(TEXT("abcdefghijklmnopqrstuvwxyz")).Len(), Profile::MaxName);

	for (const FPlayerTitle& Title : Profile::GetTitles()) { TestTrue(TEXT("Tittelen hoerer til et maal som finnes"), Title.Goal == FName() || GoalRules::Find(Title.Goal) != nullptr); }
	FGoalFacts Facts;
	FGoalBook Goals;
	const FName Wanderer(TEXT("Runs1")), Survivor(TEXT("Time3"));
	TestTrue(TEXT("En tittel som ikke er laast opp, vises ikke"), Profile::GetTitle(Wanderer, Facts, Goals).Goal == FName());
	TestTrue(TEXT("Bare en aa velge"), Profile::Move(FName(), 1, Facts, Goals) == FName());
	Facts.Runs = 10;
	Goals.Claimed.Add(Survivor);
	TestTrue(TEXT("Naadd"), Profile::GetTitle(Wanderer, Facts, Goals).Goal == Wanderer);
	TestTrue(TEXT("Hopper over de laaste"), Profile::Move(Wanderer, 1, Facts, Goals) == Survivor);
	TestTrue(TEXT("Rundt"), Profile::Move(Survivor, 1, Facts, Goals) == FName() && Profile::Move(FName(), -1, Facts, Goals) == Survivor);

	const TArray<Profile::FPlayed> Played = { { TEXT("aurora"), 3 }, { TEXT("juniper"), 9 }, { TEXT("lyric"), 9 } };
	TestTrue(TEXT("Mest spilt, og den foerste av to like"), Profile::GetFavorite(Played) == FName(TEXT("juniper")));
	TestTrue(TEXT("Ingen spilt"), Profile::GetFavorite(TArray<Profile::FPlayed>()) == FName());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHomeSceneTest, "Hordespill.Hjem.Scene", HomeTest::Flags)
bool FHomeSceneTest::RunTest(const FString&)
{
	for (int32 Index = 0; Index < MenuScene::Num; ++Index)
	{
		const EMenuScene Scene = static_cast<EMenuScene>(Index);
		TestTrue(TEXT("Lagres og leses"), MenuScene::Find(MenuScene::GetKey(Scene)) == Scene);
		TestTrue(TEXT("Fram og tilbake"), MenuScene::Move(MenuScene::Move(Scene, 1), -1) == Scene);
	}
	TestTrue(TEXT("Ukjent er dag"), MenuScene::Find(TEXT("Dawn")) == EMenuScene::Day);
	const FSceneLight Day = MenuScene::GetLight(EMenuScene::Day);
	const FSceneLight Night = MenuScene::GetLight(EMenuScene::Night);
	TestTrue(TEXT("Natten er moerkere"), Night.Strength < Day.Strength && Night.Ambient < Day.Ambient);
	TestEqual(TEXT("Runden er alltid om dagen"), MenuScene::Blend(Night, Day, 1.f).Strength, Day.Strength);
	FSceneLight A, B;
	A.Yaw = 170.f;
	B.Yaw = -170.f;
	TestEqual(TEXT("Korteste vei rundt"), MenuScene::Blend(A, B, 0.5f).Yaw, 180.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHomeTipsTest, "Hordespill.Hjem.Tips", HomeTest::Flags)
bool FHomeTipsTest::RunTest(const FString&)
{
	const FName Lyric(TEXT("lyric"));
	TestTrue(TEXT("Gaar rundt"), FString(HomeText::GetTip(Lyric, 0)) == FString(HomeText::GetTip(Lyric, HomeText::CountTips(Lyric))));
	TestTrue(TEXT("Negativt nummer"), FString(HomeText::GetTip(Lyric, -1)) == FString(HomeText::GetTip(Lyric, HomeText::CountTips(Lyric) - 1)));
	TestFalse(TEXT("Handler om figuren"), FString(HomeText::GetTip(Lyric, 0)) == FString(HomeText::GetTip(TEXT("juniper"), 0)));
	TestTrue(TEXT("En ny figur faar ogsaa et tips"), HomeText::CountTips(TEXT("someone")) > 0);
	TestTrue(TEXT("Tekst ved prikken"), HomeText::GetNews(News::Characters, 0).IsEmpty() && HomeText::GetNews(News::Characters, 2) == FString(TEXT("2 new characters")));
	TestTrue(TEXT("Versjon"), HomeText::GetVersion(TEXT("v7.1")) == FString(TEXT("Version 7.1")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHomeTeamTest, "Hordespill.Hjem.Laget", HomeTest::Flags)
bool FHomeTeamTest::RunTest(const FString&)
{
	// Figur 3 mangler modell.
	const TArray<bool> CanStand = { true, true, true, false, true };
	TArray<int32> Spots;
	TeamSpots::Assign(Spots, CanStand, 0);
	TestTrue(TEXT("Alle andre staar der"), Spots.Num() == TeamSpots::Num && Spots[0] == 1 && Spots[1] == 2 && Spots[2] == 4 && Spots[3] == INDEX_NONE);
	TeamSpots::Assign(Spots, CanStand, 2);
	TestTrue(TEXT("Den forrige faar plassen til den nye"), Spots[0] == 1 && Spots[1] == 0 && Spots[2] == 4);
	TeamSpots::Assign(Spots, TArray<bool>(), 2);
	TestTrue(TEXT("Ingen modeller"), Spots[0] == INDEX_NONE && Spots[1] == INDEX_NONE);
	TArray<bool> Many;
	for (int32 Index = 0; Index < 12; ++Index) { Many.Add(true); }
	TeamSpots::Assign(Spots, Many, 3);
	TestTrue(TEXT("Hoeyst en paa hver plass"), !Spots.Contains(3) && !Spots.Contains(INDEX_NONE) && Spots.Num() == TeamSpots::Num);
	for (int32 Spot = 0; Spot < TeamSpots::Num; ++Spot)
	{
		TestTrue(TEXT("Bak den som spilles"), TeamSpots::GetPlace(Spot).X > 100.f);
		TestEqual(TEXT("Ser mot kameraet"), TeamSpots::GetYaw(Spot, 0.f), 180.f);
	}
	for (int32 Spot = 0; Spot < TeamSpots::Num; ++Spot)
	{
		// Bildet er 960 bredt til hver side, og listen slutter ved 908.
		const float Across = MainPlaces::GetScreenX(TeamSpots::GetPlace(Spot));
		TestTrue(TEXT("Mellom listen og hoeyre kant"), Across >= -0.06f && Across < 1.f);
	}
	TestTrue(TEXT("Den til hoeyre snur seg mot midten"), TeamSpots::GetYaw(0, 1.f) > 180.f && TeamSpots::GetYaw(1, 1.f) < 180.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMainPlacesTest, "Hordespill.Hjem.Hovedmenyen", HomeTest::Flags)
bool FMainPlacesTest::RunTest(const FString&)
{
	for (int32 Count = 1; Count <= 17; ++Count)
	{
		const MainPlaces::FRow Play = MainPlaces::GetRow(0, Count);
		for (int32 Index = 1; Index < Count; ++Index)
		{
			const MainPlaces::FRow Row = MainPlaces::GetRow(Index, Count);
			TestTrue(TEXT("Play er stoerst"), Row.Text < Play.Text && Row.Size.Y < Play.Size.Y);
			TestTrue(TEXT("Stoerre enn foer"), Row.Text >= 30.f && Row.Size.Y >= 60.f);
			TestTrue(TEXT("Under Play og over tastene"), Row.Place.Y >= Play.Place.Y + Play.Size.Y && Row.Place.Y + Row.Size.Y <= MainPlaces::ListBottom);
			TestTrue(TEXT("Til venstre for figuren"), Row.Place.X + Row.Size.X <= 920.f);
			for (int32 Other = 1; Other < Index; ++Other)
			{
				const MainPlaces::FRow Before = MainPlaces::GetRow(Other, Count);
				TestTrue(TEXT("Ingen ligger oppaa hverandre"), Before.Place.X + Before.Size.X <= Row.Place.X || Before.Place.Y + Before.Size.Y <= Row.Place.Y);
			}
		}
	}
	TestTrue(TEXT("En kolonne til og med sju under Play"), !MainPlaces::HasColumns(8) && MainPlaces::HasColumns(9));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMainKeysTest, "Hordespill.Hjem.Kolonner", HomeTest::Flags)
bool FMainKeysTest::RunTest(const FString&)
{
	// Fjorten valg: Play, sju til venstre og seks til hoeyre.
	TestEqual(TEXT("Til hoeyre"), MainPlaces::GetBeside(1, 14, 1), 8);
	TestEqual(TEXT("og tilbake"), MainPlaces::GetBeside(8, 14, -1), 1);
	TestEqual(TEXT("Den korte kolonnen"), MainPlaces::GetBeside(7, 14, 1), 13);
	TestTrue(TEXT("Ytterst staar den stille"), MainPlaces::GetBeside(9, 14, 1) == 9 && MainPlaces::GetBeside(2, 14, -1) == 2);
	TestTrue(TEXT("Play og en kolonne"), MainPlaces::GetBeside(0, 14, 1) == 0 && MainPlaces::GetBeside(3, 6, 1) == 3);
	const TArray<FString> Lines = MainPlaces::SplitTitle(TEXT("PROJECT ALPHA"));
	TestTrue(TEXT("To linjer"), Lines.Num() == 2 && Lines[0] == TEXT("PROJECT") && Lines[1] == TEXT("ALPHA"));
	TestTrue(TEXT("Ett ord"), MainPlaces::SplitTitle(TEXT("ALPHA")).Num() == 1);
	TestTrue(TEXT("Figuren staar der kameraet vil"), FMath::IsNearlyEqual(MainPlaces::GetScreenX(FVector2f::ZeroVector), 0.42f, 0.001f));
	return true;
}

#endif
