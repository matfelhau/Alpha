#include "../GameText.h"
#include "../Meny/Figursider/FigurPositur.h"
#include "../Meny/RundeDetaljer.h"
#include "../Meny/RundeShow.h"
#include "../Records/CardList.h"
#include "../Records/CardWorth.h"
#include "../Records/RecordBook.h"
#include "../Records/StatBook.h"
#include "../Records/StatSample.h"
#include "../Records/TeamShare.h"
#include "../Records/Unlocks.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ShowTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FDateTime Now(2026, 12, 22, 20, 0);

	FRunRecord MakeRun(double Damage)
	{
		FRunRecord Run;
		Run.Character = TEXT("aurora");
		Run.Seconds = 200.f;
		Run.Tally.Add(ERunSum::Damage, Damage);
		return Run;
	}

	int32 Sum(const TArray<int32>& Numbers)
	{
		int32 All = 0;
		for (const int32 Number : Numbers) { All += Number; }
		return All;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCardWorthTest, "Hordespill.Resultat.KortetsAndel", ShowTest::Flags)
bool FCardWorthTest::RunTest(const FString&)
{
	int32 Levels[static_cast<int32>(EHordeUpgrade::Count)] = {};
	auto Set = [&Levels](EHordeUpgrade Card, int32 Level) { Levels[static_cast<int32>(Card)] = Level; };
	FCardWorth Worth;
	Worth.Update({ 1000.0, 0.0, 0.0 }, Levels);
	TestEqual(TEXT("Uten kort er alt spillerens eget"), Worth.Get(EHordeUpgrade::Power), 0.0);

	// Fem nivaaer Power dobler skaden, saa halvparten er kortets.
	Set(EHordeUpgrade::Power, 5);
	Worth.Update({ 1200.0, 100.0, 0.0 }, Levels);
	TestEqual(TEXT("Bare skaden etter at kortet kom"), Worth.Get(EHordeUpgrade::Power), 150.0, 0.01);
	Set(EHordeUpgrade::Tempo, 5);
	Set(EHordeUpgrade::Potency, 4);
	Worth.Update({ 1200.0, 300.0, 80.0 }, Levels);
	TestEqual(TEXT("Tempo gjoer ingenting med sporet"), Worth.Get(EHordeUpgrade::Tempo), 0.0);
	TestEqual(TEXT("Elementkortet faar det elementet gjorde"), Worth.Get(EHordeUpgrade::Potency), 40.0, 0.01);
	TestEqual(TEXT("og Power faar ikke det"), Worth.Get(EHordeUpgrade::Power), 250.0, 0.01);
	for (const EHordeUpgrade Card : { EHordeUpgrade::Swift, EHordeUpgrade::Magnet, EHordeUpgrade::Vitality, EHordeUpgrade::Mend }) { TestEqual(TEXT("Gir ingen skade"), FCardWorth::GetPart(Card, 5), 0.0); }

	Worth.Reset();
	Worth.Update({ 10.0, 0.0, 0.0 }, Levels);
	TestTrue(TEXT("En ny runde begynner paa null"), Worth.Get(EHordeUpgrade::Power) <= 5.01);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBestCardTest, "Hordespill.Resultat.BesteKort", ShowTest::Flags)
bool FBestCardTest::RunTest(const FString&)
{
	using namespace ShowTest;
	const FName Power = CardList::GetKey(EHordeUpgrade::Power, EHordeElement::Fire);
	const FName Tempo = CardList::GetKey(EHordeUpgrade::Tempo, EHordeElement::Fire);
	FStatBook Book;
	FRunRecord Run = MakeRun(1000.0);
	Run.Tally.CardDamage = { { Tempo, 120.0 }, { Power, 414.0 } };
	Run.Tally.Cards.Add(Power, FRunCard{ 2, 2, 0, 5, 4 });
	Book.Add(Run, Now);
	Book.Add(Run, Now);
	const FPastRun& Second = Book.Past[1];
	TestTrue(TEXT("Det som ga mest"), Second.BestCard.Key == Power && Second.BestCard.Percent == 41 && Second.BestCard.Stars == 5);
	TestTrue(TEXT("Gangene foer denne"), Book.Past[0].BestCard.Before == 0 && Second.BestCard.Before == 1 && Book.GetCard(Power).Best == 2);
	const FDetaljkort View = RundeDetaljer::ReadCard(Second);
	TestTrue(TEXT("Kortet paa skjermen"), View.bFound && View.Name == GameText::Power && View.Level == 4 && View.MaxLevel == UpgradeRules::MaxLevel && View.Percent == 41 && !View.Text.IsEmpty());

	Book.Add(MakeRun(1000.0), Now);
	TestTrue(TEXT("Uten kort er ingen best"), Book.Past[2].BestCard.Key.IsNone() && !RundeDetaljer::ReadCard(Book.Past[2]).bFound);
	Run.Tally.CardDamage.Reset();
	Run.Tally.CardDamage.Add(Tempo, 2.0);
	Book.Add(Run, Now);
	TestTrue(TEXT("Under en halv prosent er ingenting"), Book.Past[3].BestCard.Key.IsNone() && Book.GetCard(Tempo).Best == 0);

	Book.Past[1].BestCard.Percent = 5000;
	Book.Past[1].BestCard.Before = -3;
	Book.Limit();
	TestTrue(TEXT("Oedelagte tall holdes innenfor"), Book.Past[1].BestCard.Percent == 100 && Book.Past[1].BestCard.Before == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTeamResultTest, "Hordespill.Resultat.Laget", ShowTest::Flags)
bool FTeamResultTest::RunTest(const FString&)
{
	const FName Fire = RecordRules::GetKey(EHordeElement::Fire);
	const FName Bloom = RecordRules::GetKey(EHordeElement::Bloom);
	const FName Sound = RecordRules::GetKey(EHordeElement::Sound);
	TArray<FRunMate> Team;
	Team.Add({ TEXT("aurora"), Fire, 1000.0, 0.0, 0 });
	Team.Add({ TEXT("juniper"), Bloom, 1000.0, 14.6, 0 });
	Team.Add({ TEXT("lyric"), Sound, 1000.0, 0.0, 0 });
	TestEqual(TEXT("Alltid hundre prosent til sammen"), ShowTest::Sum(TeamShare::GetPercents(Team)), 100);
	Team[2].Damage = 1500.0;
	TestEqual(TEXT("Kronen gaar til den som gjorde mest"), TeamShare::GetCrown(Team), 2);

	TeamShare::GiveFlowers(Team, 612, false);
	TestTrue(TEXT("Blomstene er hennes naar hun er alene om Bloom"), Team[1].Flowers == 612 && Team[0].Flowers == 0);
	Team[1].Flowers = 0;
	TeamShare::GiveFlowers(Team, 612, true);
	TestTrue(TEXT("To med Bloom kan ikke skilles"), Team[0].Flowers == 0 && Team[1].Flowers == 0);

	FPastRun Run;
	Team[1].Flowers = 612;
	Run.Team = Team;
	const TArray<FDetaljmakker> View = RundeDetaljer::ReadTeam(Run);
	if (!TestEqual(TEXT("Alle tre"), View.Num(), 3)) { return false; }
	TestTrue(TEXT("Spilleren i midten"), View[0].Id == TEXT("juniper") && View[1].Id == TEXT("aurora") && View[2].Id == TEXT("lyric"));
	TestTrue(TEXT("Bare en krone"), !View[0].bCrown && !View[1].bCrown && View[2].bCrown);
	TestTrue(TEXT("Skade, blomster og liv"), View[0].Lines.Num() == 3 && View[1].Lines.Num() == 1);

	Run.Team.SetNum(1);
	TestEqual(TEXT("Uten hjelpere er det ikke noe lag"), RundeDetaljer::ReadTeam(Run).Num(), 0);
	TArray<FRunMate> Idle = { { TEXT("aurora"), Fire, 0.0, 0.0, 0 }, { TEXT("lyric"), Sound, 0.0, 0.0, 0 } };
	TestTrue(TEXT("Ingen krone uten skade"), TeamShare::GetCrown(Idle) == INDEX_NONE && ShowTest::Sum(TeamShare::GetPercents(Idle)) == 0);

	FRunCounter Counter;
	Counter.AddHealing(1, 8.f);
	Counter.AddHealing(1, -3.f);
	TestTrue(TEXT("Liv telles hos den som ga det"), Counter.GetHealing(1) == 8.0 && Counter.GetHealing(0) == 0.0);

	const FStatBook Sample = StatSample::Make();
	TestTrue(TEXT("Eksemplene har kortet og laget"), Sample.Past.Last().Team.Num() == 3 && RundeDetaljer::ReadCard(Sample.Past.Last()).bFound);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStarHeapTest, "Hordespill.Resultat.Telling", ShowTest::Flags)
bool FStarHeapTest::RunTest(const FString&)
{
	const TArray<int32> Bunches = FStjernehaug::GetBunches(200, 400.f, { 300.f, 100.f });
	TestTrue(TEXT("En bunke fram til hver boss, og resten"), Bunches == TArray<int32>{ 50, 100, 50 });
	TestEqual(TEXT("Bossene endrer aldri summen"), ShowTest::Sum(FStjernehaug::GetBunches(37, 95.f, { 11.f, 12.f, 500.f })), 37);
	TestEqual(TEXT("Uten boss er det en bunke"), FStjernehaug::GetBunches(20, 60.f, {}).Num(), 1);
	TestEqual(TEXT("Ingenting tjent"), FStjernehaug::GetBunches(0, 60.f, { 10.f }).Num(), 0);

	for (const int32 Reward : { 1, 7, 90, 284, 14400 })
	{
		const TArray<int32> Parts = FStjernehaug::GetBunches(Reward, 400.f, { 100.f, 300.f });
		FStjernehaug Heap;
		Heap.Start(Parts);
		TestTrue(TEXT("Aldri for mange stjerner"), Heap.GetStars().Num() > 0 && Heap.GetStars().Num() <= FStjernehaug::MaxStars + Parts.Num());
		TestEqual(TEXT("Begynner paa null"), Heap.GetCounted(0.f), 0);
		int32 Before = 0;
		bool bGrows = true;
		for (float Time = 0.f; Time <= Heap.GetLength(); Time += 0.05f)
		{
			bGrows &= Heap.GetCounted(Time) >= Before;
			Before = Heap.GetCounted(Time);
		}
		TestTrue(TEXT("Gaar bare oppover"), bGrows);
		TestEqual(TEXT("Slutter paa hele summen"), Heap.GetCounted(Heap.GetLength()), Reward);
		TestTrue(TEXT("Varer ikke lenge"), Heap.GetLength() < 5.f);
		for (const FStjernehaug::FStar& Star : Heap.GetStars()) { TestTrue(TEXT("Innenfor skjermen"), FMath::Abs(Star.Place.X) <= 1.f && Star.Place.Y >= 0.f && Star.Place.Y <= 1.f); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeShowTest, "Hordespill.Resultat.HoppOver", ShowTest::Flags)
bool FRundeShowTest::RunTest(const FString&)
{
	TestTrue(TEXT("Slaar rekorden"), FRundeShow::IsRecord(201.f, 200.f));
	TestFalse(TEXT("Det samme sekundet er ikke en rekord"), FRundeShow::IsRecord(200.8f, 200.1f));
	TestFalse(TEXT("Den foerste runden har ingenting aa slaa"), FRundeShow::IsRecord(200.f, 0.f));

	FRundeShow Show;
	Show.Start(false, {}, false);
	TestTrue(TEXT("Ingenting aa vise, rett til tallene"), !Show.IsOn() && !Show.Press() && Show.GetCover() == 0.f);

	Show.Start(true, { 20 }, true);
	TestTrue(TEXT("Rekorden foerst"), Show.GetScene() == ERundeScene::Record);
	TestTrue(TEXT("Et trykk fra kampen brukes opp uten aa hoppe"), Show.Press() && Show.IsOn());
	Show.Tick(FRundeShow::RecordSeconds - 0.01f);
	TestEqual(TEXT("Resultatet blinker ikke fram imellom"), Show.GetCover(), 1.f);
	Show.Tick(0.02f);
	TestTrue(TEXT("og saa stjernene"), Show.GetScene() == ERundeScene::Count);
	Show.Tick(Show.GetStars().GetLength());
	TestTrue(TEXT("Det nye til slutt"), Show.GetScene() == ERundeScene::Unlocked && Show.GetCover() == 1.f);
	Show.Tick(FRundeShow::UnlockedSeconds);
	TestFalse(TEXT("Gaar over av seg selv"), Show.IsOn());

	Show.Start(false, {}, true);
	TestTrue(TEXT("Uten rekord og stjerner er bare det nye igjen"), Show.GetScene() == ERundeScene::Unlocked);
	Show.Start(true, { 20 }, true);
	Show.Tick(0.5f);
	Show.Press();
	TestFalse(TEXT("Ett trykk hopper over alt"), Show.IsOn());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FUnlockTest, "Hordespill.Resultat.Nytt", ShowTest::Flags)
bool FUnlockTest::RunTest(const FString&)
{
	using namespace ShowTest;
	FRecordBook Records;
	FStatBook Stats;
	FRunRecord Run = MakeRun(100.0);
	Run.KillsByKind[static_cast<int32>(EHordeKind::Skitter)] = 4;
	Run.KillsByKind[static_cast<int32>(EHordeKind::Bellwether)] = 1;
	Run.Fights.Add({ EHordeKind::Bellwether, 40.f, true, 150.f });
	const FName Power = CardList::GetKey(EHordeUpgrade::Power, EHordeElement::Fire);
	Run.Tally.Cards.Add(Power, FRunCard{ 1, 1, 0, 3, 1 });
	auto Play = [&]()
	{
		const FUnlockBase Before = FUnlockBase::Read(Records, Stats);
		Records.Add(Run, Now);
		Stats.Add(Run, Now);
		return FUnlockBase::Compare(Before, FUnlockBase::Read(Records, Stats));
	};
	const TArray<FUnlock> First = Play();
	if (!TestEqual(TEXT("Bossen, fienden og kortet"), First.Num(), 3)) { return false; }
	TestTrue(TEXT("Bossen foerst, og bare en gang"), First[0].Type == EUnlock::Boss && First[0].Key == RecordRules::GetKey(EHordeKind::Bellwether));
	TestTrue(TEXT("Saa resten"), First[1].Type == EUnlock::Enemy && First[1].Key == RecordRules::GetKey(EHordeKind::Skitter) && First[2].Type == EUnlock::Card && First[2].Key == Power);
	TestEqual(TEXT("Ikke nytt den andre gangen"), Play().Num(), 0);

	int32 Poses = 0;
	for (int32 Times = 2; Times < BondRules::Runs[BondRules::MaxLevel - 1]; ++Times)
	{
		for (const FUnlock& Each : Play()) { Poses += Each.Type == EUnlock::Pose && Each.Key == Run.Character ? 1 : 0; }
	}
	int32 Locked = 0;
	for (int32 Pose = 0; Pose < BondRules::NumPoses; ++Pose) { Locked += BondRules::IsOpen(EBondGift::Pose, Pose, 0) ? 0 : 1; }
	TestEqual(TEXT("Hver positur meldes en gang"), Poses, Locked);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStrikeTest, "Hordespill.Resultat.Positur", ShowTest::Flags)
bool FStrikeTest::RunTest(const FString&)
{
	UFigurPositur* Poses = NewObject<UFigurPositur>(NewObject<UGameInstance>(GEngine));
	const int32 Chosen = Poses->GetPose(TEXT("aurora"));
	bool bUp = true;
	Poses->Strike(TEXT("aurora"), 2, [&bUp] { return bUp; });
	TestEqual(TEXT("Rekorden bruker sin egen positur"), Poses->GetClipNow(TEXT("aurora")), PoseRules::GetClip(2));
	TestEqual(TEXT("De andre staar som foer"), Poses->GetClipNow(TEXT("lyric")), PoseRules::GetClip(Poses->GetPose(TEXT("lyric"))));
	TestEqual(TEXT("Valget er det samme"), Poses->GetPose(TEXT("aurora")), Chosen);
	bUp = false;
	TestEqual(TEXT("Tilbake naar resultatet er borte"), Poses->GetClipNow(TEXT("aurora")), PoseRules::GetClip(Chosen));
	return true;
}

#endif
