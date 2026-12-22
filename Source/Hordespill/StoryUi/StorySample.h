#pragma once

#include "StoryView.h"

/** Kapittel 1 slik det er foreslaatt, til bilder og proever. Reglene i historien eier de ekte tekstene. */
namespace StorySample
{
	inline FStoryChapterView GetChapter()
	{
		FStoryChapterView View;
		View.Title = TEXT("The Stolen Bell");
		View.About = { TEXT("It has been noon for a week."), TEXT("Somebody took the bell that rings in the evening.") };
		View.Rounds = {
			{ TEXT("Too Much Daylight"), TEXT("Hold out for 4 minutes"), TEXT("Clock"), 7, true, 4 },
			{ TEXT("Follow the Bell"), TEXT("Reach four places in 5 minutes"), TEXT("Flag"), 3, true, 5 },
			{ TEXT("Red Threads"), TEXT("Cut three threads"), TEXT("Thread"), 0, true, 5 },
			{ TEXT("The Bellwether"), TEXT("Boss"), TEXT("Bell"), 0, false, 4 } };
		View.RewardId = TEXT("juniper");
		View.RewardName = TEXT("Juniper");
		View.RewardElement = TEXT("Bloom");
		View.RewardTint = FLinearColor(FColor(0x8C, 0xE0, 0x8F));
		return View;
	}

	inline FChapterDoneView GetDone()
	{
		FChapterDoneView View;
		View.Lines = { TEXT("The bell is"), TEXT("back") };
		View.Stars = 3;
		View.FastMinutes = 4;
		View.Starlight = 100;
		View.Unlocked = TEXT("Endless");
		View.RewardId = TEXT("juniper");
		View.RewardName = TEXT("Juniper");
		View.RewardTint = FLinearColor(FColor(0x8C, 0xE0, 0x8F));
		return View;
	}

	inline FRunGoalView GetRunGoal() { return { TEXT("Red Threads"), TEXT("Cut three threads"), 1, 3, -1.f }; }
}
