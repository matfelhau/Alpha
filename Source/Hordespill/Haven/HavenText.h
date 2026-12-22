#pragma once

#include "CoreMinimal.h"
#include "HavenSim.h"

/** Teksten i Haven, paa engelsk. Samtalene staar i HavenTalk.cpp, oenskene i HavenBoard.cpp og det de gjoer i HavenLife.cpp. */
namespace HavenText
{
	inline const TCHAR* const Haven = TEXT("Haven");
	inline const TCHAR* const Level = TEXT("Haven level");
	inline const TCHAR* const AtHome = TEXT("At home");
	inline const TCHAR* const Complete = TEXT("Every place is open");
	inline const TCHAR* const YouChoose = TEXT("You choose");
	inline const TCHAR* const Next = TEXT("Next");
	inline const TCHAR* const ChooseNow = TEXT("Choose what to build");
	inline const TCHAR* const SomethingToSay = TEXT("Wants to talk");
	inline const TCHAR* const RewardReady = TEXT("Reward ready");
	inline const TCHAR* const BuildFirst = TEXT("What do we build first?");
	inline const TCHAR* const BuildNext = TEXT("What do we build next?");
	inline const TCHAR* const Build = TEXT("Build");
	inline const TCHAR* const Built = TEXT("Built");
	inline const TCHAR* const NothingNew = TEXT("She has told you everything for now. Come back after your next run.");
	inline const TCHAR* const Continue = TEXT("Continue");
	inline const TCHAR* const NotMet = TEXT("Not met yet");
	inline const TCHAR* const NotBeaten = TEXT("Not beaten yet");
	inline const TCHAR* const Unknown = TEXT("???");
	inline const TCHAR* const BestTime = TEXT("Best time");
	inline const TCHAR* const NoWishes = TEXT("No wishes right now");
	inline const TCHAR* const Accept = TEXT("I\u2019ll do it");
	inline const TCHAR* const Claim = TEXT("Claim");
	inline const TCHAR* const Pin = TEXT("Pin");
	inline const TCHAR* const Pinned = TEXT("Pinned");
	inline const TCHAR* const Unpin = TEXT("Unpin");
	inline const TCHAR* const ThanksToo = TEXT("She will have something to say");
	inline const TCHAR* const OnStage = TEXT("On stage tonight");
	inline const TCHAR* const NextPerformer = TEXT("Who plays");

	inline const TCHAR* const KeysMove = TEXT("W / S");
	inline const TCHAR* const KeysSide = TEXT("A / D");
	inline const TCHAR* const KeysFigure = TEXT("Q / E");
	inline const TCHAR* const KeyEnter = TEXT("Enter");
	inline const TCHAR* const KeyEscape = TEXT("Esc");
	inline const TCHAR* const Choose = TEXT("Choose");
	inline const TCHAR* const Open = TEXT("Open");
	inline const TCHAR* const Reply = TEXT("Reply");
	inline const TCHAR* const Character = TEXT("Character");
	inline const TCHAR* const Back = TEXT("Back");

	inline const TCHAR* GetName(EHavenPlace Place)
	{
		switch (Place)
		{
		case EHavenPlace::Board: return TEXT("Notice Board");
		case EHavenPlace::Trophies: return TEXT("Trophy Hall");
		case EHavenPlace::Workshop: return TEXT("Workshop");
		case EHavenPlace::Library: return TEXT("Library");
		case EHavenPlace::Stage: return TEXT("Stage");
		default: return YouChoose;
		}
	}
	inline const TCHAR* GetDetail(EHavenPlace Place)
	{
		switch (Place)
		{
		case EHavenPlace::Board: return TEXT("Wishes from everyone at home");
		case EHavenPlace::Trophies: return TEXT("Every boss you have beaten");
		case EHavenPlace::Workshop: return TEXT("All your weapons in one place");
		case EHavenPlace::Library: return TEXT("All the stories you\u2019ve found");
		case EHavenPlace::Stage: return TEXT("Where Lyric plays at night");
		default: return TEXT("");
		}
	}
	inline FString GetRunsLeft(int32 Runs) { return FString::Printf(TEXT("%d more %s"), Runs, Runs == 1 ? TEXT("run") : TEXT("runs")); }
	inline FString GetOpensAt(int32 HavenLevel) { return FString::Printf(TEXT("Opens at level %d"), HavenLevel); }
	inline FString GetBeaten(int32 Times) { return Times == 1 ? FString(TEXT("Beaten once")) : FString::Printf(TEXT("Beaten %d times"), Times); }
	/** Nivaaet der stedet kan komme foerst. */
	inline int32 GetFirstLevel(EHavenPlace Place) { return Place == EHavenPlace::Board ? 1 : Place == EHavenPlace::Trophies ? 2 : HavenRules::FirstChoice; }
}
