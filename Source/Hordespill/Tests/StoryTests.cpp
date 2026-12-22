#include "../Story/StoryBook.h"
#include "../Story/StorySim.h"
#include "../HordespillTypes.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace StoryTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Kjoerer til runden er over. Way flytter spilleren, og faar framgangen saa langt. */
	template <typename FWay>
	int32 Play(FStorySim& Story, int32 Fps, float Most, FWay Way)
	{
		int32 Ends = 0;
		FStoryMoment Moment;
		for (int32 Frame = 1; Frame <= FMath::RoundToInt(Most * Fps); ++Frame)
		{
			Moment.RunTime = static_cast<float>(Frame) / Fps;
			Way(Moment);
			Ends += Story.Step(1.f / Fps, Moment) ? 1 : 0;
		}
		return Ends;
	}

	/** Gaar rett til neste sted med vanlig fart. */
	void Walk(const FStorySim& Story, FStoryMoment& Moment, int32 Fps)
	{
		const int32 Next = Story.GetNextPlace();
		if (Next == INDEX_NONE) { return; }
		const FVector2f Way = Story.GetPlaces()[Next].Position - Moment.Player;
		Moment.Player += Way.GetSafeNormal() * FMath::Min(Way.Size(), Hordespill::PlayerSpeed / Fps);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryDataTest, "Hordespill.Historie.KapitleneHengerSammen", StoryTest::Flags)
bool FStoryDataTest::RunTest(const FString&)
{
	TArray<FName> Ids;
	for (const FStoryChapter& Chapter : StoryData::GetChapters())
	{
		TestTrue(TEXT("Kapitlet har runder"), Chapter.Runs.Num() > 0);
		TestFalse(TEXT("Id-en er ny"), Ids.Contains(FName(Chapter.Id)));
		Ids.Add(FName(Chapter.Id));
		for (const FStoryRun& Run : Chapter.Runs)
		{
			TestFalse(TEXT("Id-en er ny"), Ids.Contains(FName(Run.Id)));
			Ids.Add(FName(Run.Id));
			TestTrue(TEXT("Hoeyst fire replikker"), Run.Before.Num() <= StoryRules::MostLines && Run.After.Num() <= StoryRules::MostLines);
			TestTrue(TEXT("En runde med fast tid kan ikke ha stjerne for tid"), Run.Kind != EStoryGoal::Survive || Run.Star == EStoryStar::Kills);
			TestTrue(TEXT("Den tredje stjernen har et tall"), Run.Star == EStoryStar::Kills ? Run.StarKills > 0 : Run.StarSeconds > 0.f);
			TestTrue(TEXT("Den kan tas foer fristen"), Run.Star == EStoryStar::Kills || Run.Seconds <= 0.f || Run.StarSeconds < Run.Seconds);
			const bool bPlaces = Run.Kind == EStoryGoal::Reach || Run.Kind == EStoryGoal::Cut;
			TestTrue(TEXT("Stedene hoerer til maalet"), bPlaces == (Run.Places.Num() > 0) && (!bPlaces || Run.HoldTime > 0.f));
			TestTrue(TEXT("Bossen finnes"), Run.Kind != EStoryGoal::Boss || (EnemyKinds::IsBoss(Run.Boss) && Run.BossSeconds < Run.StarSeconds));
			for (const FVector2f& Place : Run.Places)
			{
				TestTrue(TEXT("Hele ringen er inne i arenaen"), FMath::Max(FMath::Abs(Place.X), FMath::Abs(Place.Y)) + Run.Radius < Hordespill::ArenaHalfSize);
				TestTrue(TEXT("Spilleren starter utenfor"), Place.Size() > Run.Radius);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStorySurviveTest, "Hordespill.Historie.HoldUt", StoryTest::Flags)
bool FStorySurviveTest::RunTest(const FString&)
{
	const FStoryRun& Run = *StoryData::FindRun(0, 0);
	for (const int32 Fps : { 20, 60, 240 })
	{
		FStorySim Story;
		TestFalse(TEXT("Vanlig runde"), Story.IsActive() || Story.Step(1.f, FStoryMoment()));
		Story.Start(0, 0, Run);
		TestEqual(TEXT("Ikke over foer tiden er ute"), StoryTest::Play(Story, Fps, Run.Seconds - 1.f, [](FStoryMoment& Moment) { Moment.Kills = 10; }), 0);
		float Left = 0.f;
		TestTrue(TEXT("Ett sekund igjen"), Story.GetTimeLeft(Left) && FMath::Abs(Left - 1.f) < 0.01f && Story.GetState() == EStoryState::Running && Story.GetStars() == 0);
		Story.Start(0, 0, Run);
		TestEqual(TEXT("Slutter en gang"), StoryTest::Play(Story, Fps, Run.Seconds + 10.f, [&Run](FStoryMoment& Moment) { Moment.Kills = Run.StarKills; }), 1);
		TestTrue(TEXT("Klart, og tiden stopper naar maalet er naadd"), Story.IsCleared() && FMath::Abs(Story.GetTime() - Run.Seconds) < 0.1f);
		TestTrue(TEXT("Alle stjernene"), Story.GetStars() == StoryStars::All && Story.GetDone() == Story.GetNeeded());
	}
	FStorySim Story;
	Story.Start(0, 0, Run);
	StoryTest::Play(Story, 60, Run.Seconds + 10.f, [&Run](FStoryMoment& Moment) { Moment.Kills = Run.StarKills - 1; });
	TestEqual(TEXT("For faa drap"), Story.GetStars(), StoryStars::Cleared | StoryStars::NoFall);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryReachTest, "Hordespill.Historie.FoelgKlokken", StoryTest::Flags)
bool FStoryReachTest::RunTest(const FString&)
{
	const FStoryRun& Run = *StoryData::FindRun(0, 1);
	for (const int32 Fps : { 20, 60, 240 })
	{
		FStorySim Story;
		Story.Start(0, 1, Run);
		int32 MostOpen = 0;
		const int32 Ends = StoryTest::Play(Story, Fps, Run.Seconds + 20.f, [&Story, &MostOpen, Fps](FStoryMoment& Moment)
		{
			StoryTest::Walk(Story, Moment, Fps);
			int32 Open = 0;
			for (const FStoryPlace& Place : Story.GetPlaces()) { Open += Place.bShown && !Place.bDone ? 1 : 0; }
			MostOpen = FMath::Max(MostOpen, Open);
		});
		TestTrue(TEXT("Ett sted om gangen"), Ends == 1 && MostOpen == 1);
		TestTrue(TEXT("Den som gaar rett dit, faar alle stjernene"), Story.GetStars() == StoryStars::All && Story.GetDone() == Run.Places.Num());
	}
	FStorySim Story;
	Story.Start(0, 1, Run);
	TestEqual(TEXT("Den som staar stille, faar en slutt"), StoryTest::Play(Story, 60, Run.Seconds + 20.f, [](FStoryMoment&) {}), 1);
	TestTrue(TEXT("og klarer den ikke"), Story.GetState() == EStoryState::Failed && Story.GetStars() == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryCutTest, "Hordespill.Historie.KlippTraadene", StoryTest::Flags)
bool FStoryCutTest::RunTest(const FString&)
{
	const FStoryRun& Run = *StoryData::FindRun(0, 2);
	FStorySim Story;
	Story.Start(0, 2, Run);
	TestTrue(TEXT("Alle er framme fra start"), Story.GetPlaces().Num() == 3 && Story.GetPlaces()[0].bShown && Story.GetPlaces()[2].bShown);

	FStoryMoment Moment;
	Moment.Player = Run.Places[1];
	Story.Step(Run.HoldTime * 0.5f, Moment);
	TestTrue(TEXT("Den spilleren staar i, er neste"), Story.GetNextPlace() == 1 && Story.IsInRing() && FMath::Abs(Story.GetPlaces()[1].Held - 0.5f) < 0.001f);
	TestTrue(TEXT("Horden vokser fortere i ringen"), FMath::Abs(Story.GetHordeTime(100.f) - 100.f - Run.HoldTime * 0.5f * (Run.Rush - 1.f)) < 0.01f);
	Moment.Player += FVector2f(Run.Radius + 1.f, 0.f);
	const float Before = Story.GetHordeTime(0.f);
	Story.Step(Run.HoldTime * 0.5f, Moment);
	TestTrue(TEXT("Utenfor gaar den sakte tilbake"), !Story.IsInRing() && FMath::Abs(Story.GetPlaces()[1].Held - 0.5f + 0.5f * StoryRules::Slip) < 0.001f && Story.GetHordeTime(0.f) == Before);

	for (const int32 Fps : { 20, 60, 240 })
	{
		Story.Start(0, 2, Run);
		TestEqual(TEXT("Slutter en gang"), StoryTest::Play(Story, Fps, 400.f, [&Story, Fps](FStoryMoment& Now) { StoryTest::Walk(Story, Now, Fps); }), 1);
		TestTrue(TEXT("Rett fra traad til traad gir alle stjernene"), Story.GetStars() == StoryStars::All);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryFallTest, "Hordespill.Historie.BossOgFall", StoryTest::Flags)
bool FStoryFallTest::RunTest(const FString&)
{
	const FStoryRun& Run = *StoryData::FindRun(0, 3);
	FStorySim Story;
	Story.Start(0, 3, Run);
	float Left = 0.f;
	TestFalse(TEXT("Ingen frist"), Story.GetTimeLeft(Left));
	TestTrue(TEXT("Reiser seg en gang"), Story.GetUp() && Story.HasFallen());
	TestFalse(TEXT("men ikke to"), Story.GetUp());
	TestEqual(TEXT("Slutter naar bossen er slaatt"), StoryTest::Play(Story, 60, Run.StarSeconds + 20.f, [&Run](FStoryMoment& Moment) { Moment.bBossDown = Moment.RunTime >= Run.StarSeconds - 10.f; }), 1);
	TestEqual(TEXT("Den som falt, mangler den ene"), Story.GetStars(), StoryStars::Cleared | StoryStars::Third);
	Story.Fail();
	TestTrue(TEXT("En klart runde kan ikke tapes"), Story.IsCleared());

	Story.Start(0, 3, Run);
	Story.Fail();
	FStoryMoment Moment;
	Moment.bBossDown = true;
	TestTrue(TEXT("En tapt runde blir ikke klart"), !Story.Step(1.f, Moment) && Story.GetState() == EStoryState::Failed && Story.GetStars() == 0 && !Story.GetUp());
	Story.Stop();
	TestFalse(TEXT("Vanlig runde igjen"), Story.IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStoryBookTest, "Hordespill.Historie.Framgang", StoryTest::Flags)
bool FStoryBookTest::RunTest(const FString&)
{
	const FStoryChapter& Chapter = *StoryData::FindChapter(0);
	const int32 Last = Chapter.Runs.Num() - 1;
	FStoryBook Book;
	TestTrue(TEXT("Bare den foerste er aapen"), Book.IsOpen(0, 0) && !Book.IsOpen(0, 1) && Book.GetNextRun(0) == 0);
	TestTrue(TEXT("Endless aapnes av kapittel 1 eller gamle rekorder"), !Book.IsEndlessOpen(false) && Book.IsEndlessOpen(true));
	Book.Finish(0, 0, 0, 100.f);
	Book.Finish(0, 0, StoryStars::NoFall, 100.f);
	TestFalse(TEXT("En tapt runde teller ikke"), Book.IsCleared(0, 0));

	FStoryFinish Result = Book.Finish(0, 0, StoryStars::Cleared | StoryStars::NoFall, 240.f);
	TestTrue(TEXT("To stjerner"), Result.NewStars == (StoryStars::Cleared | StoryStars::NoFall) && !Result.bChapterDone && Book.IsOpen(0, 1) && !Book.IsOpen(0, 2));
	Result = Book.Finish(0, 0, StoryStars::Cleared | StoryStars::Third, 250.f);
	TestTrue(TEXT("Den siste i et nytt forsoek"), Result.NewStars == StoryStars::Third && Book.GetStars(0, 0) == StoryStars::All && Book.GetBest(0, 0) == 240.f);

	for (int32 Run = 1; Run < Last; ++Run) { TestFalse(TEXT("Ikke ferdig ennaa"), Book.Finish(0, Run, StoryStars::Cleared, 200.f).bChapterDone); }
	Result = Book.Finish(0, Last, StoryStars::Cleared, 200.f);
	TestTrue(TEXT("Kapitlet er ferdig"), Result.bChapterDone && Result.Starlight == Chapter.Starlight && Book.IsChapterDone(0) && Book.IsEndlessOpen(false));
	Result = Book.Finish(0, Last, StoryStars::All, 150.f);
	TestTrue(TEXT("Belonningen kommer en gang"), !Result.bChapterDone && Result.Starlight == 0);
	TestEqual(TEXT("Alle stjernene telles"), Book.CountStars(0), 3 + (Last - 1) + 3);
	TestTrue(TEXT("Ukjente runder"), !Book.IsOpen(9, 0) && !Book.IsChapterDone(9) && Book.Finish(9, 0, StoryStars::All, 1.f).NewStars == 0);

	Book.Runs.FindOrAdd(FName(Chapter.Runs[0].Id)).Stars = 255;
	Book.Runs.FindOrAdd(FName(Chapter.Runs[1].Id)) = FStoryRecord{ StoryStars::Third, -4.f };
	Book.Limit();
	TestTrue(TEXT("Umulige tall ryddes"), Book.GetStars(0, 0) == StoryStars::All && Book.GetStars(0, 1) == 0 && Book.GetBest(0, 1) == 0.f);
	return true;
}

#endif
