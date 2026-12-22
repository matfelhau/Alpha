#include "../Goals/GoalSim.h"
#include "../Goals/GoalText.h"
#include "../Goals/NextGoal.h"
#include "../Fiender/PatternSim.h"
#include "../Goals/RunQuest.h"
#include "../Goals/SGoalSide.h"
#include "../Goals/SecretGoal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GoalTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	constexpr int32 At(EHordeKind Kind) { return static_cast<int32>(Kind); }
	const FGoal& Get(const TCHAR* Id) { return *GoalRules::Find(FName(Id)); }

	const FGoalStatus* FindRow(const TArray<FGoalStatus>& Rows, const TCHAR* Id)
	{
		for (const FGoalStatus& Row : Rows) { if (FName(Row.Goal->Id) == FName(Id)) { return &Row; } }
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGoalTableTest, "Hordespill.Maal.TabellenErRiktig", GoalTest::Flags)
bool FGoalTableTest::RunTest(const FString&)
{
	const TConstArrayView<FGoal> Goals = GoalRules::GetGoals();
	for (int32 Index = 0; Index < Goals.Num(); ++Index)
	{
		const FGoal& Goal = Goals[Index];
		TestTrue(TEXT("Maal og beloenning er over null"), Goal.Target > 0 && Goal.Starlight > 0);
		TestTrue(TEXT("Navnet er unikt"), GoalRules::Find(FName(Goal.Id)) == &Goal);
		TestTrue(TEXT("Maalet har tekst"), !GoalText::GetName(Goal).IsEmpty());
		const bool bNeedsKind = Goal.Measure == EGoalMeasure::KindKills || Goal.Measure == EGoalMeasure::KindInRun;
		TestTrue(TEXT("Fienden er satt naar den trengs"), bNeedsKind == (Goal.Kind != EHordeKind::Count));
		for (int32 Before = 0; Before < Index; ++Before)
		{
			// Oenskene fra figurene er ikke serier i Milestones.
			if (Goal.IsWish() || Goals[Before].IsWish() || !Goals[Before].IsSameSeries(Goal)) { continue; }
			TestTrue(TEXT("Serien staar samlet"), Goals[Index - 1].IsSameSeries(Goal));
			TestTrue(TEXT("Serien stiger"), Goals[Before].Target < Goal.Target);
		}
	}
	TestTrue(TEXT("Ukjent navn"), GoalRules::Find(FName(TEXT("Nope"))) == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGoalValueTest, "Hordespill.Maal.Telling", GoalTest::Flags)
bool FGoalValueTest::RunTest(const FString&)
{
	using namespace GoalTest;
	FGoalFacts Facts;
	Facts.Runs = 4;
	Facts.LongestRun = 848.9f;
	Facts.KillsByKind[At(EHordeKind::Gloamling)] = 700;
	Facts.KillsByKind[At(EHordeKind::Bellwether)] = 3;
	Facts.MostInRun[At(EHordeKind::Skitter)] = 31;
	Facts.Flowers = 100;
	FGoalRun Run;
	Run.Seconds = 61.f;
	Run.KillsByKind[At(EHordeKind::Skitter)] = 12;
	Run.KillsByKind[At(EHordeKind::Bellwether)] = 2;
	Run.Flowers = 5;

	TestEqual(TEXT("Drap teller alle slag"), GoalRules::GetValue(Get(TEXT("Kills1")), Facts), 703);
	TestEqual(TEXT("Drap i runden legges til"), GoalRules::GetValue(Get(TEXT("Kills1")), Facts, &Run), 717);
	TestEqual(TEXT("Hele sekunder"), GoalRules::GetValue(Get(TEXT("Time3")), Facts), 848);
	TestEqual(TEXT("Tiden begynner paa null hver runde"), GoalRules::GetValue(Get(TEXT("Time3")), Facts, &Run), 61);
	TestEqual(TEXT("Bosser"), GoalRules::GetValue(Get(TEXT("Bosses1")), Facts, &Run), 5);
	TestEqual(TEXT("Samme boss to ganger er ett slag"), GoalRules::GetValue(Get(TEXT("BothBosses")), Facts, &Run), 1);
	Run.KillsByKind[At(EHordeKind::MotherLantern)] = 1;
	TestEqual(TEXT("Begge bossene"), GoalRules::GetValue(Get(TEXT("BothBosses")), Facts, &Run), 2);
	TestEqual(TEXT("Flest i en runde"), GoalRules::GetValue(Get(TEXT("SkitterHunt")), Facts), 31);
	TestEqual(TEXT("Bare denne runden"), GoalRules::GetValue(Get(TEXT("SkitterHunt")), Facts, &Run), 12);
	TestEqual(TEXT("Blomster"), GoalRules::GetValue(Get(TEXT("Flowers1")), Facts, &Run), 105);
	TestEqual(TEXT("Runden teller foerst naar den er over"), GoalRules::GetValue(Get(TEXT("Runs1")), Facts, &Run), 4);

	Facts.KillsByKind[At(EHordeKind::Gloamling)] = GoalRules::MaxAmount;
	Facts.KillsByKind[At(EHordeKind::Skitter)] = GoalRules::MaxAmount;
	Facts.KillsByKind[At(EHordeKind::Lancer)] = GoalRules::MaxAmount;
	TestEqual(TEXT("Store tall gaar ikke rundt"), GoalRules::GetValue(Get(TEXT("Kills3")), Facts, &Run), GoalRules::MaxAmount);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGoalClaimTest, "Hordespill.Maal.Beloenning", GoalTest::Flags)
bool FGoalClaimTest::RunTest(const FString&)
{
	using namespace GoalTest;
	const FName First(TEXT("Kills1")), Second(TEXT("Kills2"));
	FGoalFacts Facts;
	FGoalBook Book;
	Facts.KillsByKind[0] = 999;
	TestEqual(TEXT("Ikke naadd gir ingenting"), GoalRules::Claim(First, Facts, Book), 0);
	TestEqual(TEXT("Ingenting er krysset av"), Book.Claimed.Num(), 0);
	Facts.KillsByKind[0] = 10000;
	TestTrue(TEXT("Klart"), GoalRules::GetStatus(Get(TEXT("Kills1")), Facts, Book).State == EGoalState::Ready);
	Book.TogglePin(First);
	TestEqual(TEXT("Beloenningen"), GoalRules::Claim(First, Facts, Book), Get(TEXT("Kills1")).Starlight);
	TestTrue(TEXT("Loesnes naar det er hentet"), Book.Pinned == FName());
	TestEqual(TEXT("Bare en gang"), GoalRules::Claim(First, Facts, Book), 0);
	TestTrue(TEXT("Resten av serien venter til den hentes"), GoalRules::Claim(Second, Facts, Book) > 0);
	TestEqual(TEXT("Ukjent maal"), GoalRules::Claim(FName(TEXT("Nope")), Facts, Book), 0);
	TestEqual(TEXT("To er hentet"), Book.Claimed.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGoalListTest, "Hordespill.Maal.Listen", GoalTest::Flags)
bool FGoalListTest::RunTest(const FString&)
{
	using namespace GoalTest;
	FGoalFacts Facts;
	FGoalBook Book;
	TArray<FGoalStatus> Rows = GoalRules::GetMilestones(Facts, Book);
	TestTrue(TEXT("Det foerste i serien vises"), FindRow(Rows, TEXT("Kills1")) != nullptr);
	TestTrue(TEXT("Resten venter"), FindRow(Rows, TEXT("Kills2")) == nullptr);
	const int32 NumSeries = Rows.Num();

	Facts.LongestRun = 1000.f;
	Rows = GoalRules::GetMilestones(Facts, Book);
	TestTrue(TEXT("Klare staar foerst"), Rows[0].State == EGoalState::Ready && FName(Rows[0].Goal->Id) == FName(TEXT("Time1")));

	GoalRules::Claim(FName(TEXT("Time1")), Facts, Book);
	Rows = GoalRules::GetMilestones(Facts, Book);
	TestTrue(TEXT("Neste i serien tar over"), FindRow(Rows, TEXT("Time1")) == nullptr && FindRow(Rows, TEXT("Time2")) != nullptr);
	GoalRules::Claim(FName(TEXT("Time2")), Facts, Book);
	GoalRules::Claim(FName(TEXT("Time3")), Facts, Book);
	Rows = GoalRules::GetMilestones(Facts, Book);
	TestTrue(TEXT("En ferdig serie staar sist"), Rows.Last().State == EGoalState::Claimed && FName(Rows.Last().Goal->Id) == FName(TEXT("Time3")));
	TestEqual(TEXT("Alltid en rad per serie"), Rows.Num(), NumSeries);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGoalBookTest, "Hordespill.Maal.Boken", GoalTest::Flags)
bool FGoalBookTest::RunTest(const FString&)
{
	using namespace GoalTest;
	const FName Hunt(TEXT("SkitterHunt")), Bosses(TEXT("BothBosses"));
	FGoalBook Book;
	TestTrue(TEXT("Fest"), Book.TogglePin(Hunt) && Book.Pinned == Hunt);
	TestTrue(TEXT("Bare ett om gangen"), Book.TogglePin(Bosses) && Book.Pinned == Bosses);
	TestTrue(TEXT("Loesne"), Book.TogglePin(Bosses) && Book.Pinned == FName());
	TestFalse(TEXT("Ukjent"), Book.TogglePin(FName(TEXT("Nope"))));
	Book.Claimed.Add(Hunt);
	TestFalse(TEXT("Hentet"), Book.TogglePin(Hunt));

	Book.Pinned = Hunt;
	Book.Claimed.Add(FName(TEXT("FromAnotherVersion")));
	Book.Limit();
	TestTrue(TEXT("Et hentet maal kan ikke vaere festet"), Book.Pinned == FName());
	TestEqual(TEXT("Hentede maal fra andre versjoner huskes"), Book.Claimed.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGoalQuestTest, "Hordespill.Maal.FestetIRunden", GoalTest::Flags)
bool FGoalQuestTest::RunTest(const FString&)
{
	using namespace GoalTest;
	FGoalFacts Facts;
	Facts.MostInRun[At(EHordeKind::Skitter)] = 31;
	FGoalBook Book;
	FGoalQuest Quest;
	FGoalRun Run;
	Quest.Start(Facts, Book);
	TestTrue(TEXT("Uten festet maal vises ingenting"), Quest.GetShown() == 0.f && !Quest.Update(0.1f, Run));

	Book.TogglePin(FName(TEXT("SkitterHunt")));
	Quest.Start(Facts, Book);
	TestTrue(TEXT("Vises"), Quest.GetShown() == 1.f);
	TestEqual(TEXT("Begynner paa null"), Quest.GetValue(), 0);
	Run.KillsByKind[At(EHordeKind::Skitter)] = 39;
	TestFalse(TEXT("Ikke ennaa"), Quest.Update(0.1f, Run));
	Run.KillsByKind[At(EHordeKind::Skitter)] = 44;
	TestTrue(TEXT("Naadd"), Quest.Update(0.1f, Run) && Quest.IsDone());
	TestFalse(TEXT("Meldes bare en gang"), Quest.Update(0.1f, Run));
	TestTrue(TEXT("Staar litt"), Quest.GetShown() == 1.f);
	Quest.Update(FGoalQuest::DoneSeconds, Run);
	TestTrue(TEXT("Forsvinner"), Quest.GetGoal() == nullptr && Quest.GetShown() == 0.f);

	Facts.MostInRun[At(EHordeKind::Skitter)] = 44;
	Quest.Start(Facts, Book);
	TestTrue(TEXT("Alt naadd vises ikke paa nytt"), Quest.GetGoal() == nullptr);

	Book.TogglePin(FName(TEXT("Kills1")));
	Facts.KillsByKind[0] = 990;
	Quest.Start(Facts, Book);
	TestEqual(TEXT("Samlede maal fortsetter der de var"), Quest.GetValue(), 990);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGoalNextTest, "Hordespill.Maal.DeNeste", GoalTest::Flags)
bool FGoalNextTest::RunTest(const FString&)
{
	auto Make = [](const TCHAR* Id, float Progress)
	{
		FNextGoal Goal;
		Goal.Id = FName(Id);
		Goal.Progress = Progress;
		return Goal;
	};
	const TArray<FNextGoal> All = { Make(TEXT("A"), 0.2f), Make(TEXT("B"), 0.8f), Make(TEXT("Ferdig"), 1.f), Make(TEXT("C"), 0.8f), Make(TEXT("D"), 0.5f) };
	const TArray<FNextGoal> Picked = NextGoals::Pick(All);
	if (!TestEqual(TEXT("Tre"), Picked.Num(), NextGoals::NumShown)) { return false; }
	TestTrue(TEXT("Naermest foerst, og like beholder rekkefoelgen"), Picked[0].Id == FName(TEXT("B")) && Picked[1].Id == FName(TEXT("C")) && Picked[2].Id == FName(TEXT("D")));
	TestEqual(TEXT("Tom liste"), NextGoals::Pick(TArray<FNextGoal>()).Num(), 0);

	FGoalFacts Facts;
	Facts.LongestRun = 848.f;
	FGoalBook Book;
	const TArray<FGoalStatus> Rows = GoalRules::GetMilestones(Facts, Book);
	const TArray<FNextGoal> Next = NextGoals::FromMilestones(Rows);
	TestEqual(TEXT("Det som er klart, er ikke et neste maal"), Next.Num(), Rows.Num() - 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGoalScrollTest, "Hordespill.Maal.Rulling", GoalTest::Flags)
bool FGoalScrollTest::RunTest(const FString&)
{
	constexpr int32 Visible = SGoalSide::NumVisible;
	TestEqual(TEXT("Et klikk paa en synlig rad flytter ikke listen"), SGoalSide::GetFirst(1, Visible, Visible + 3), 1);
	TestEqual(TEXT("Ned"), SGoalSide::GetFirst(0, Visible, Visible + 3), 1);
	TestEqual(TEXT("Opp"), SGoalSide::GetFirst(3, 1, Visible + 3), 1);
	TestEqual(TEXT("Aldri forbi slutten"), SGoalSide::GetFirst(9, Visible + 2, Visible + 3), 3);
	TestEqual(TEXT("En kort liste staar stille"), SGoalSide::GetFirst(0, 1, 2), 0);
	TestEqual(TEXT("Tom liste"), SGoalSide::GetFirst(0, 0, 0), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGoalTextTest, "Hordespill.Maal.Tekst", GoalTest::Flags)
bool FGoalTextTest::RunTest(const FString&)
{
	using namespace GoalTest;
	TestTrue(TEXT("Drap"), GoalText::GetName(Get(TEXT("Kills2"))) == FString(TEXT("Defeat 10,000 enemies")));
	TestTrue(TEXT("Tid"), GoalText::GetName(Get(TEXT("Time3"))) == FString(TEXT("Survive 15 minutes")));
	TestTrue(TEXT("Fiende i en runde"), GoalText::GetName(Get(TEXT("SkitterHunt"))) == FString(TEXT("Defeat 40 Skitters in one run")));
	TestTrue(TEXT("Klokke"), GoalText::GetCount(Get(TEXT("Time3")), 848) == FString(TEXT("14:08 / 15:00")));
	TestTrue(TEXT("Aldri mer enn maalet"), GoalText::GetCount(Get(TEXT("Flowers2")), 7000) == FString(TEXT("5,000 / 5,000")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGoalWishTest, "Hordespill.Maal.Oensker", GoalTest::Flags)
bool FGoalWishTest::RunTest(const FString&)
{
	FGoal Wish;
	Wish.Id = TEXT("TestWish");
	Wish.Measure = EGoalMeasure::Flowers;
	Wish.Target = 50;
	Wish.From = TEXT("juniper");
	FGoalFacts Facts;
	Facts.Flowers = 700;
	FGoalBook Book;
	TestTrue(TEXT("Ikke begynt foer det er tatt imot"), GoalRules::GetStatus(Wish, Facts, Book).Value == 0 && GoalRules::GetStatus(Wish, Facts, Book).State == EGoalState::Open);
	TestTrue(TEXT("Tatt imot en gang"), GoalRules::Accept(Wish, Facts, Book) && !GoalRules::Accept(Wish, Facts, Book));
	Facts.Flowers = 730;
	TestEqual(TEXT("Teller bare det nye"), GoalRules::GetStatus(Wish, Facts, Book).Value, 30);
	Facts.Flowers = 750;
	TestTrue(TEXT("Klart"), GoalRules::GetStatus(Wish, Facts, Book).State == EGoalState::Ready);

	Wish.Measure = EGoalMeasure::KindInRun;
	Wish.Id = TEXT("TestWish2");
	TestFalse(TEXT("Et maal per runde kan ikke vaere et oenske"), GoalRules::Accept(Wish, Facts, Book));
	TestFalse(TEXT("Milestones er ikke oensker"), GoalRules::Accept(GoalTest::Get(TEXT("Kills1")), Facts, Book));
	for (const FGoal& Goal : GoalRules::GetGoals()) { TestFalse(TEXT("Oensker i tabellen teller over flere runder"), Goal.IsWish() && Goal.IsPerRun()); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunQuestDrawTest, "Hordespill.Maal.OppdrageneTrekkes", GoalTest::Flags)
bool FRunQuestDrawTest::RunTest(const FString&)
{
	int32 Best = 0;
	for (int32 Group = 0; Group < FRunQuests::Num; ++Group)
	{
		int32 Most = 0;
		TestTrue(TEXT("Nok aa velge i"), FRunQuests::GetGroup(Group).Num() >= 2);
		for (const FRunQuest& Quest : FRunQuests::GetGroup(Group))
		{
			TestTrue(TEXT("Maal, beloenning og tekst"), Quest.Target > 0 && Quest.Starlight > 0 && !GoalText::GetName(Quest).IsEmpty());
			TestTrue(TEXT("Ikke loest fra start"), FRunQuests::GetValue(Quest, FRunQuestFacts()) < Quest.Target);
			Most = FMath::Max(Most, Quest.Starlight);
		}
		Best += Most;
	}
	TestTrue(TEXT("Alle tre gir mindre enn to minutter i en runde"), Best <= 40);

	FRunQuests Quests;
	TestFalse(TEXT("Ingenting foer runden"), Quests.IsStarted());
	const FRunQuest* Before[FRunQuests::Num] = {};
	bool bAllNew = true;
	TArray<const FRunQuest*> Seen;
	for (int32 Seed = 0; Seed < 60; ++Seed)
	{
		Quests.Start(Seed);
		for (int32 Index = 0; Index < FRunQuests::Num; ++Index)
		{
			const FRunQuest* Quest = Quests.GetRow(Index).Quest;
			bAllNew &= Quest && Quest != Before[Index];
			Before[Index] = Quest;
			Seen.AddUnique(Quest);
		}
	}
	TestTrue(TEXT("Nye i hver runde"), bAllNew);
	TestEqual(TEXT("Alle kan komme"), Seen.Num(), FRunQuests::GetGroup(0).Num() + FRunQuests::GetGroup(1).Num() + FRunQuests::GetGroup(2).Num());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunQuestRewardTest, "Hordespill.Maal.OppdrageneGirStarlight", GoalTest::Flags)
bool FRunQuestRewardTest::RunTest(const FString&)
{
	FRunQuests Quests;
	Quests.Start(3);
	int32 All = 0;
	for (int32 Index = 0; Index < FRunQuests::Num; ++Index) { All += Quests.GetRow(Index).Quest->Starlight; }
	FRunQuestFacts Facts;
	TestEqual(TEXT("Ingenting i starten"), Quests.Update(0.1f, Facts), 0);
	Facts.Seconds = 900.f;
	Facts.Level = 30;
	Facts.Unhurt = 200.f;
	Facts.Rings = 2;
	for (int32& Kills : Facts.KillsByKind) { Kills = 600; }
	TestEqual(TEXT("Alle tre"), Quests.Update(0.1f, Facts), All);
	Facts = FRunQuestFacts();
	TestEqual(TEXT("Aldri to ganger"), Quests.Update(1.f, Facts), 0);
	TestTrue(TEXT("Loest blir staaende"), Quests.GetRow(0).bDone && Quests.GetRow(0).DoneTime > 0.f && Quests.GetRow(0).GetProgress() == 1.f);
	Quests.Start(4);
	TestFalse(TEXT("En ny runde begynner paa nytt"), Quests.GetRow(0).bDone || Quests.GetRow(1).bDone || Quests.GetRow(2).bDone);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunQuestWatchTest, "Hordespill.Maal.RingerOgSkade", GoalTest::Flags)
bool FRunQuestWatchTest::RunTest(const FString&)
{
	const FVector2f Here(100.f, 0.f);
	const FVector2f Outside(100.f + PatternTuning::Distance + 1.f, 0.f);
	FRunQuestWatch Watch;
	Watch.Update(0.f, Here, 100.f, false);
	Watch.Update(30.f, Here, 100.f, false);
	TestEqual(TEXT("Uten skade"), Watch.GetUnhurt(), 30.f);
	Watch.Update(31.f, Here, 80.f, false);
	Watch.Update(33.f, Here, 95.f, false);
	TestEqual(TEXT("Teller fra siste skade, og mer liv er ikke skade"), Watch.GetUnhurt(), 2.f);

	Watch.Update(40.f, Here, 95.f, true);
	Watch.Update(41.f, Here, 95.f, true);
	TestEqual(TEXT("Fortsatt inne"), Watch.GetRings(), 0);
	Watch.Update(45.f, Outside, 95.f, false);
	Watch.Update(46.f, Outside, 95.f, false);
	TestEqual(TEXT("Ute, og talt en gang"), Watch.GetRings(), 1);
	Watch.Update(100.f, Here, 95.f, true);
	Watch.Update(101.f + FRunQuestWatch::RingSeconds, Outside, 95.f, false);
	TestEqual(TEXT("For sent"), Watch.GetRings(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSecretGoalTest, "Hordespill.Maal.Hemmelige", GoalTest::Flags)
bool FSecretGoalTest::RunTest(const FString&)
{
	FSecretFacts Facts;
	TestEqual(TEXT("Ingen er funnet fra start"), SecretGoals::CountFound(Facts), 0);
	TArray<FName> Ids;
	for (const FSecretGoal& Secret : SecretGoals::GetAll())
	{
		TestFalse(TEXT("Egen id"), Ids.Contains(FName(Secret.Id)));
		Ids.Add(FName(Secret.Id));
		TestTrue(TEXT("Navn, hint og tekst"), *Secret.Name != 0 && *Secret.Hint != 0 && *Secret.Text != 0);
	}
	Facts.StillSeconds = 59.0;
	Facts.LowestHealth = 12.0;
	Facts.ShortestRun = 95.0;
	TestEqual(TEXT("Nesten er ikke nok"), SecretGoals::CountFound(Facts), 0);
	Facts.StillSeconds = 60.0;
	Facts.LowestHealth = 4.0;
	Facts.ShortestRun = 21.0;
	TestEqual(TEXT("Lavest er best for to av dem"), SecretGoals::CountFound(Facts), 3);
	return true;
}

#endif
