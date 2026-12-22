#include "StoryData.h"

// Historien er godkjent av Mathias 2026-12-22. Tider, tall, steder og replikker er forslag og kan endres fritt. Id-ene er lagret paa disk.
namespace
{
	const TCHAR* const Aurora = TEXT("aurora");
	const TCHAR* const Juniper = TEXT("juniper");

	FStoryChapter MakeStolenBell()
	{
		FStoryChapter Chapter;
		Chapter.Id = TEXT("stolen-bell");
		Chapter.Name = TEXT("The Stolen Bell");
		Chapter.About[0] = TEXT("The sun has not set for a week.");
		Chapter.About[1] = TEXT("Somebody took the bell that rings in the evening.");
		Chapter.Ending = TEXT("The bell rings again");
		Chapter.Figure = Juniper;
		Chapter.Starlight = 300;

		FStoryRun& Daylight = Chapter.Runs.AddDefaulted_GetRef();
		Daylight.Id = TEXT("too-much-daylight");
		Daylight.Name = TEXT("Too Much Daylight");
		Daylight.Goal = TEXT("Survive for 4 minutes");
		Daylight.Kind = EStoryGoal::Survive;
		Daylight.Minutes = 4;
		Daylight.Seconds = 240.f;
		Daylight.Star = EStoryStar::Kills;
		Daylight.StarKills = 600;
		Daylight.Before = {
			{ Aurora, TEXT("Is it still noon?") },
			{ Juniper, TEXT("It has been noon for a week.") },
			{ Juniper, TEXT("My lilies are exhausted.") } };

		FStoryRun& Follow = Chapter.Runs.AddDefaulted_GetRef();
		Follow.Id = TEXT("follow-the-bell");
		Follow.Name = TEXT("Follow the Bell");
		Follow.Goal = TEXT("Reach the bell four times");
		Follow.Kind = EStoryGoal::Reach;
		Follow.Minutes = 4;
		Follow.Seconds = 300.f;
		Follow.StarSeconds = 210.f;
		Follow.Places = { FVector2f(1500.f, 900.f), FVector2f(-400.f, -1900.f), FVector2f(-1900.f, 700.f), FVector2f(900.f, 1900.f) };
		Follow.HoldTime = 6.f;
		Follow.Pause = 22.f;
		Follow.Before = {
			{ Juniper, TEXT("Hear that? That is our evening bell.") },
			{ Aurora, TEXT("Then why is it moving?") } };

		FStoryRun& Threads = Chapter.Runs.AddDefaulted_GetRef();
		Threads.Id = TEXT("red-threads");
		Threads.Name = TEXT("Red Threads");
		Threads.Goal = TEXT("Cut three threads");
		Threads.Kind = EStoryGoal::Cut;
		Threads.Minutes = 4;
		Threads.StarSeconds = 240.f;
		Threads.Places = { FVector2f(1400.f, 1100.f), FVector2f(500.f, -1700.f), FVector2f(-1700.f, 300.f) };
		Threads.HoldTime = 40.f;
		Threads.Rush = 1.8f;
		Threads.Before = {
			{ Aurora, TEXT("Red thread. Everywhere.") },
			{ Juniper, TEXT("Somebody has been sewing.") } };

		FStoryRun& Sheep = Chapter.Runs.AddDefaulted_GetRef();
		Sheep.Id = TEXT("the-bellwether");
		Sheep.Name = TEXT("The Bellwether");
		Sheep.Goal = TEXT("Take back the bell");
		Sheep.Kind = EStoryGoal::Boss;
		Sheep.Minutes = 4;
		Sheep.StarSeconds = 240.f;
		Sheep.Boss = EHordeKind::Bellwether;
		Sheep.BossSeconds = 90.f;
		Sheep.Before = {
			{ Juniper, TEXT("That sheep is wearing our bell.") },
			{ Aurora, TEXT("Excuse me. We need that back.") } };
		Sheep.After = {
			{ Aurora, TEXT("I rang it. Nothing happened.") },
			{ Juniper, TEXT("Then something is holding the sun.") } };
		return Chapter;
	}
}

const TArray<FStoryChapter>& StoryData::GetChapters()
{
	static const TArray<FStoryChapter> Chapters = { MakeStolenBell() };
	return Chapters;
}

const FStoryChapter* StoryData::FindChapter(int32 Chapter)
{
	return GetChapters().IsValidIndex(Chapter) ? &GetChapters()[Chapter] : nullptr;
}

const FStoryRun* StoryData::FindRun(int32 Chapter, int32 Run)
{
	const FStoryChapter* Found = FindChapter(Chapter);
	return Found && Found->Runs.IsValidIndex(Run) ? &Found->Runs[Run] : nullptr;
}
