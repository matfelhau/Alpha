#include "HomeText.h"

namespace
{
	struct FTips
	{
		const TCHAR* Character;
		TConstArrayView<const TCHAR*> Lines;
	};

	const FTips& FindTips(FName Character)
	{
		static const TCHAR* const Aurora[] =
		{
			TEXT("Every third sweep is wider and stronger.\nStep in close when it comes around."),
			TEXT("Her Burst hits harder on enemies\nher element already marks."),
			TEXT("Pick her element before you leave.\nEach one changes how she fights."),
		};
		static const TCHAR* const Lyric[] =
		{
			TEXT("Hit the beat to build a chain.\nEvery hit makes her rings stronger."),
			TEXT("Let a beat pass and the chain is gone.\nKeep the rhythm, even on the run."),
			TEXT("Encore replays her latest rings.\nSave it for when the horde closes in."),
		};
		static const TCHAR* const Juniper[] =
		{
			TEXT("Enemies she reaps turn into flowers.\nA full garden is a loaded weapon."),
			TEXT("Harvest makes every flower explode.\nLead the horde through the garden first."),
			TEXT("Overgrowth roots enemies in place.\nUse it to catch your breath."),
		};
		static const TCHAR* const Anyone[] =
		{
			TEXT("Pick up crystals to level up.\nEvery level is a new card."),
			TEXT("Keep moving.\nMost of the horde is slower than you."),
			TEXT("Bosses leave a chest behind.\nIt is worth the detour."),
		};
		static const FTips All[] = { { TEXT("aurora"), Aurora }, { TEXT("lyric"), Lyric }, { TEXT("juniper"), Juniper }, { TEXT(""), Anyone } };
		for (const FTips& Tips : All) { if (Character == FName(Tips.Character)) { return Tips; } }
		return All[UE_ARRAY_COUNT(All) - 1];
	}
}

FString HomeText::GetNews(FName Place, int32 Count)
{
	if (Count <= 0) { return FString(); }
	if (Place == News::Characters) { return Count == 1 ? FString(TEXT("New character")) : FString::Printf(TEXT("%d new characters"), Count); }
	if (Place == News::Milestones) { return Count == 1 ? FString(TEXT("Reward ready")) : FString::Printf(TEXT("%d rewards ready"), Count); }
	if (Place == News::Secrets) { return Count == 1 ? FString(TEXT("Secret found")) : FString::Printf(TEXT("%d secrets found"), Count); }
	return TEXT("New");
}

FString HomeText::GetVersion(const FString& Version)
{
	const int32 Skip = Version.Len() > 0 && Version[0] == TEXT('v') ? 1 : 0;
	return FString::Printf(TEXT("Version %s"), *Version + Skip);
}

const TCHAR* HomeText::GetName(EMenuScene Which)
{
	switch (Which)
	{
	case EMenuScene::Evening: return TEXT("Evening");
	case EMenuScene::Night: return TEXT("Night");
	default: return TEXT("Day");
	}
}

FString HomeText::GetStepNumber(int32 Number, int32 Total) { return FString::Printf(TEXT("%d of %d"), Number, Total); }

const TCHAR* HomeText::GetTitle(EFirstStep Step)
{
	switch (Step)
	{
	case EFirstStep::Move: return TEXT("Move around");
	case EFirstStep::Collect: return TEXT("Pick up a crystal");
	case EFirstStep::PickCard: return TEXT("Reach the next level");
	case EFirstStep::UseAbility: return TEXT("Use an ability");
	default: return TEXT("");
	}
}

const TCHAR* HomeText::GetDetail(EFirstStep Step)
{
	switch (Step)
	{
	case EFirstStep::Move: return YouAttack;
	case EFirstStep::Collect: return TEXT("Defeated enemies drop EXP");
	case EFirstStep::PickCard: return TEXT("Then choose one of three cards");
	case EFirstStep::UseAbility: return TEXT("They recharge on their own");
	default: return TEXT("");
	}
}

int32 HomeText::CountTips(FName Character) { return FindTips(Character).Lines.Num(); }

const TCHAR* HomeText::GetTip(FName Character, int32 Number)
{
	const TConstArrayView<const TCHAR*> Lines = FindTips(Character).Lines;
	return Lines[(Number % Lines.Num() + Lines.Num()) % Lines.Num()];
}
