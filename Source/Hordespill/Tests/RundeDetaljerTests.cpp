#include "../GameText.h"
#include "../Meny/BildeUtklipp.h"
#include "../Meny/HoldSim.h"
#include "../Meny/MenyFlyt.h"
#include "../Meny/MenyMelding.h"
#include "../Meny/RundeDetaljer.h"
#include "../Meny/RundeHistorie.h"
#include "../Records/CardList.h"
#include "../Records/RecordBook.h"
#include "../Records/RunCounter.h"
#include "../Records/RunRank.h"
#include "../Records/StatBook.h"
#include "../Records/StatSample.h"
#include "../Shop/HordeProgress.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace DetailTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FDateTime Now(2026, 12, 22, 0, 30);

	FPastRun MakePast(float Seconds, int32 Kills, int32 Hits)
	{
		FPastRun Run;
		Run.Seconds = Seconds;
		Run.Kills = Kills;
		Run.Hits = Hits;
		Run.Element = RecordRules::GetKey(EHordeElement::Fire);
		return Run;
	}

	void AddCard(FPastRun& Run, EHordeUpgrade Card, int32 Level) { Run.Cards.Add({ CardList::GetKey(Card, RecordRules::GetElement(Run.Element)), Level }); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunRankTest, "Hordespill.Runde.Karakter", DetailTest::Flags)
bool FRunRankTest::RunTest(const FString&)
{
	using namespace DetailTest;
	const FRunRanks Top = RunRank::Get(MakePast(RunRank::Seconds[2], 3000, 5));
	TestTrue(TEXT("Akkurat paa grensen gir S"), Top.Time == ERunRank::S && Top.Kills == ERunRank::S && Top.Hits == ERunRank::S && Top.Total == ERunRank::S);
	const FRunRanks Short = RunRank::Get(MakePast(30.f, 5, 0));
	TestTrue(TEXT("En kort runde uten treff er ikke god"), Short.Hits == ERunRank::S && Short.Total <= ERunRank::B);
	const FRunRanks Hurt = RunRank::Get(MakePast(RunRank::Seconds[2], 3000, 200));
	TestTrue(TEXT("Mange treff trekker ned"), Hurt.Hits == ERunRank::C && Hurt.Total < ERunRank::S);
	for (int32 Index = 0; Index < 2; ++Index) { TestTrue(TEXT("Grensene er i rekkefoelge"), RunRank::Seconds[Index] < RunRank::Seconds[Index + 1] && RunRank::Kills[Index] < RunRank::Kills[Index + 1] && RunRank::HitsPerMinute[Index] > RunRank::HitsPerMinute[Index + 1]); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunNameTest, "Hordespill.Runde.NavnPaaBuild", DetailTest::Flags)
bool FRunNameTest::RunTest(const FString&)
{
	using namespace DetailTest;
	FPastRun Run = MakePast(300.f, 100, 3);
	TestEqual(TEXT("Uten kort"), RunRank::GetName(Run), FString(GameText::Run::FreshStart));
	AddCard(Run, EHordeUpgrade::Tempo, 3);
	TestEqual(TEXT("Element og kort"), RunRank::GetName(Run), FString(TEXT("Ember Storm")));
	TestEqual(TEXT("Ett kort"), RunRank::GetText(Run), FString(TEXT("Fast attacks.")));
	AddCard(Run, EHordeUpgrade::Potency, 5);
	TestEqual(TEXT("Elementet staar allerede i navnet"), RunRank::GetName(Run), FString(TEXT("Ember Storm")));
	TestEqual(TEXT("To kort"), RunRank::GetText(Run), FString(TEXT("A strong element, with fast attacks.")));
	Run.Cards.Add({ CardList::GetKey(FCardId{ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::Fusion, EHordeFusion::WildGarden }), 0 });
	TestEqual(TEXT("Fusion gaar foran"), RunRank::GetName(Run), FString(GameText::WildGarden));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunPathTest, "Hordespill.Runde.Veien", DetailTest::Flags)
bool FRunPathTest::RunTest(const FString&)
{
	FRunPath Path;
	int32 Kills = 0;
	for (float Time = 0.f; Time < 1800.f; Time += 0.5f) { Path.Update(Time, FVector2f(Time * 100.f, 0.f), Kills += 2); }
	TestTrue(TEXT("Blir aldri lengre enn taket"), Path.Points.Num() <= FRunPath::MaxPoints && Path.Points.Num() > FRunPath::MaxPoints / 3);
	TestEqual(TEXT("Like mange tall som punkter"), Path.Kills.Num(), Path.Points.Num());
	int32 Sum = 0;
	for (const int32 Count : Path.Kills) { Sum += Count; }
	TestTrue(TEXT("Drapene foelger med naar veien tynnes ut"), Sum <= Kills && Sum >= Kills - 2 * FMath::CeilToInt32(2.f * Path.Step) - 2);
	bool bEven = true;
	for (int32 Index = 0; Index < Path.Points.Num(); ++Index) { bEven &= FMath::IsNearlyEqual(Path.Points[Index].X, 100.f * Path.Step * Index, 60.f); }
	TestTrue(TEXT("Plassen passer med tiden"), bEven);

	FPastRun Run;
	TestFalse(TEXT("En gammel runde har ingen vei"), Run.HasPath());
	Run.PathStep = 2.f;
	Run.Path = { FVector2f(0.f, 0.f), FVector2f(100.f, 0.f), FVector2f(100.f, 50.f) };
	Run.PathKills = { 0, 1, 2 };
	TestTrue(TEXT("Mellom to punkter"), Run.HasPath() && Run.GetPlace(1.f).Equals(FVector2f(50.f, 0.f)));
	TestTrue(TEXT("Etter slutten"), Run.GetPlace(99.f).Equals(FVector2f(100.f, 50.f)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunMapTest, "Hordespill.Runde.Kartet", DetailTest::Flags)
bool FRunMapTest::RunTest(const FString&)
{
	const FVector2f Corner(100.f, 270.f);
	const FVector2f Size(1220.f, 690.f);
	for (const float Far : { 0.f, 500.f, 90000.f })
	{
		const TArray<FVector2f> Path = { FVector2f(0.f, 0.f), FVector2f(Far, 0.f), FVector2f(Far, 2.f * Far) };
		const FRundeKart Map = FRundeKart::Fit(Path, Corner, Size, 80.f);
		for (const FVector2f& Point : Path)
		{
			const FVector2f Place = Map.Place(Point) - Corner;
			TestTrue(TEXT("Innenfor margen"), Place.X >= 79.f && Place.Y >= 79.f && Place.X <= Size.X - 79.f && Place.Y <= Size.Y - 79.f);
		}
		TestTrue(TEXT("Aldri for mange prikker"), Map.GetDots(Path, 0.01f).Num() <= FRundeKart::MaxDots);
	}
	const FRundeKart Map = FRundeKart::Fit({ FVector2f(0.f, 0.f), FVector2f(1000.f, 1000.f) }, Corner, Size, 80.f);
	const FVector2f Start = Map.Place(FVector2f(0.f, 0.f));
	TestTrue(TEXT("Framover er opp, og hoeyre er hoeyre"), Map.Place(FVector2f(1000.f, 0.f)).Y < Start.Y && Map.Place(FVector2f(0.f, 1000.f)).X > Start.X);
	const TArray<FVector2f> Dots = Map.GetDots({ FVector2f(0.f, 0.f), FVector2f(1000.f, 0.f), FVector2f(1000.f, 1000.f) }, 13.f);
	bool bEven = Dots.Num() > 3;
	for (int32 Index = 1; Index < Dots.Num(); ++Index) { bEven &= FVector2f::Distance(Dots[Index - 1], Dots[Index]) <= 13.1f; }
	TestTrue(TEXT("Jevn avstand, ogsaa rundt hjoerner"), bEven);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunDetailTest, "Hordespill.Runde.Detaljene", DetailTest::Flags)
bool FRunDetailTest::RunTest(const FString&)
{
	using namespace DetailTest;
	FStatBook Book;
	TestFalse(TEXT("Uten runder"), FRundeDetaljer::Read(Book, 0, Now).bFound);
	Book.Past = { MakePast(500.f, 900, 9), MakePast(700.f, 800, 4), MakePast(600.f, 1000, 4) };
	Book.Past[2].Closest = { 2.4, 301.f };
	const FRundeDetaljer View = FRundeDetaljer::Read(Book, 2, Now);
	TestTrue(TEXT("Bare det som skjedde, er et hoeydepunkt"), View.Highlights.Num() == 1 && View.Highlights[0].Time == TEXT("5:01") && View.Highlights[0].Value == GameText::HealthLeft(3));
	if (!TestTrue(TEXT("Begge sammenligningene"), View.Best.Num() == 6 && View.Previous.Num() == 6)) { return false; }
	TestTrue(TEXT("Mot den lengste runden"), View.Best[0].Other == TEXT("11:40") && !View.Best[0].bBetter && View.Best[1].bBetter);
	TestFalse(TEXT("Like mange treff er ikke bedre"), View.Best[5].bBetter);
	const FRundeDetaljer First = FRundeDetaljer::Read(Book, 0, Now);
	TestTrue(TEXT("Den foerste har ingen foer seg"), First.Previous.Num() == 0 && First.Best.Num() == 6 && First.Highlights.Num() == 0);
	TestTrue(TEXT("Faerre treff er bedre"), FRundeDetaljer::Compare(Book.Past[1], Book.Past[0])[5].bBetter);

	FDetaljvalg Choice;
	Choice.MoveTab(-1);
	TestTrue(TEXT("Stopper foerst"), Choice.Tab == EDetaljfane::Rank);
	for (int32 Step = 0; Step < static_cast<int32>(EDetaljfane::Count); ++Step) { Choice.MoveTab(1); }
	TestTrue(TEXT("og sist"), Choice.Tab == EDetaljfane::Path);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunHistoryTest, "Hordespill.Runde.Historikk", DetailTest::Flags)
bool FRunHistoryTest::RunTest(const FString&)
{
	using namespace DetailTest;
	TestEqual(TEXT("Samme dag"), RundeHistorie::GetDay(FDateTime(2026, 12, 22), Now), FString(GameText::Run::Today));
	TestEqual(TEXT("En time siden, men foer midnatt"), RundeHistorie::GetDay(FDateTime(2026, 12, 21, 23, 40), Now), FString(GameText::Run::Yesterday));
	TestEqual(TEXT("Lenger siden"), RundeHistorie::GetDay(FDateTime(2026, 12, 3), Now), FString(TEXT("Dec 3")));
	const FStatBook Book = StatSample::Make();
	const TArray<FHistorierad> Rows = RundeHistorie::Read(Book, Now);
	if (!TestEqual(TEXT("Alle rundene"), Rows.Num(), Book.Past.Num())) { return false; }
	TestTrue(TEXT("Nyeste foerst"), Rows[0].Index == Book.Past.Num() - 1 && Rows.Last().Index == 0);
	for (const FHistorierad& Row : Rows)
	{
		TestTrue(TEXT("Kortene faar plass"), Row.Cards.Num() <= RundeHistorie::MaxCards);
		TestTrue(TEXT("Eksemplene har alt siden viser"), !Row.Name.IsEmpty() && Book.Past[Row.Index].HasPath() && Book.Past[Row.Index].BiggestHit.Value > 0.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunLastTest, "Hordespill.Runde.SisteRunde", DetailTest::Flags)
bool FRunLastTest::RunTest(const FString&)
{
	UHordeProgress* Progress = NewObject<UHordeProgress>(NewObject<UGameInstance>(GEngine));
	// Slaar ogsaa av lagringen, saa testen aldri skriver til disk.
	Progress->ShowSample();
	TestEqual(TEXT("Ingen runde ennaa"), Progress->GetLastRun(), static_cast<int32>(INDEX_NONE));
	FRunRecord Run;
	Run.Character = TEXT("aurora");
	Run.Seconds = 100.f;
	Progress->BeginRun();
	Progress->EndRun(Run);
	TestTrue(TEXT("Runden som var over"), Progress->GetLastRun() == Progress->GetStats().Past.Num() - 1 && Progress->GetStats().Past.Last().Seconds == 100.f);
	Progress->BeginRun();
	TestEqual(TEXT("En ny runde er i gang"), Progress->GetLastRun(), static_cast<int32>(INDEX_NONE));
	Run.Seconds = 1.f;
	Progress->EndRun(Run);
	TestEqual(TEXT("Et feiltrykk teller ikke"), Progress->GetLastRun(), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunEndTest, "Hordespill.Runde.AvsluttSelv", DetailTest::Flags)
bool FRunEndTest::RunTest(const FString&)
{
	FHoldSim Hold;
	TestFalse(TEXT("Skjer ikke av seg selv"), Hold.Tick(10.f));
	Hold.Press();
	TestFalse(TEXT("Et kort trykk er ikke nok"), Hold.Tick(FHoldSim::Seconds * 0.6f));
	Hold.Release();
	Hold.Tick(FHoldSim::Seconds);
	TestEqual(TEXT("og den renner tom"), Hold.GetShare(), 0.f);
	Hold.Press();
	int32 Times = 0;
	for (int32 Step = 0; Step < 100; ++Step) { Times += Hold.Tick(0.05f) ? 1 : 0; }
	TestEqual(TEXT("Skjer en gang"), Times, 1);

	FSluttValg Choice;
	Choice.Press();
	TestFalse(TEXT("Keep playing er markert foerst, og kan holdes uten at noe skjer"), Choice.Tick(FHoldSim::Seconds * 2.f));
	Choice.Mark(true);
	Choice.Press();
	Choice.Tick(FHoldSim::Seconds * 0.6f);
	Choice.Mark(false);
	TestFalse(TEXT("Enter er holdt nede, men musa gikk til Keep playing"), Choice.Tick(FHoldSim::Seconds) || Choice.Tick(FHoldSim::Seconds));
	Choice.Mark(true);
	TestFalse(TEXT("Tilbake paa knappen maa den trykkes paa nytt"), Choice.Tick(FHoldSim::Seconds * 2.f));
	Choice.Press();
	Choice.Tick(FHoldSim::Seconds * 0.6f);
	Choice.Mark(true);
	TestTrue(TEXT("Musa som ligger stille paa knappen, avbryter ikke"), Choice.Tick(FHoldSim::Seconds * 0.6f));

	const TOptional<EMenyside> Page = MenyMelding::GetSide(TEXT("end-run"));
	if (!TestTrue(TEXT("Siden er meldt inn"), Page.IsSet())) { return false; }
	FMenyFlyt Flow;
	Flow.Confirm();
	Flow.StartRun();
	Flow.FinishEntering();
	Flow.Back();
	Flow.Open(TEXT("end-run"));
	TestTrue(TEXT("Aapnes fra pausen, og runden staar"), Flow.GetSide() == Page.GetValue() && Flow.IsHoldingRun());
	Flow.PlayerDied();
	TestTrue(TEXT("Rett til resultatet"), Flow.GetSide() == EMenyside::Result && Flow.GetDepth() == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunShareTest, "Hordespill.Runde.DeleBilde", DetailTest::Flags)
bool FRunShareTest::RunTest(const FString&)
{
	FDelebilde Whole{ 4, 3, {} };
	for (uint8 Index = 0; Index < 12; ++Index) { Whole.Pixels.Add(FColor(Index, 0, 0, 0)); }
	const FDelebilde Part = Whole.Crop(FIntRect(1, 1, 3, 9));
	TestTrue(TEXT("Klippes ut, og kuttes ved kanten"), Part.IsValid() && Part.Width == 2 && Part.Height == 2);
	TestTrue(TEXT("De riktige pikslene, uten gjennomsiktighet"), Part.Pixels[0] == FColor(5, 0, 0, 255) && Part.Pixels[3] == FColor(10, 0, 0, 255));
	TestFalse(TEXT("Helt utenfor"), Whole.Crop(FIntRect(10, 10, 20, 20)).IsValid());
	return true;
}

#endif
