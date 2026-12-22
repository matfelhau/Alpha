#include "TeamSim.h"

FName TeamRules::GetAssist(const TArray<FName>& Abilities)
{
	static const FName Known[] = { FName(TEXT("Burst")), FName(TEXT("Encore")), FName(TEXT("Overgrowth")), FName(TEXT("Flashpoint")), FName(TEXT("SafeGarden")), FName(TEXT("Drizzle")), FName(TEXT("Nightfall")), FName(TEXT("SecondDraft")) };
	for (const FName& Ability : Abilities)
	{
		for (const FName& Name : Known)
		{
			if (Ability == Name) { return Name; }
		}
	}
	return FName();
}

bool FTeamPick::Toggle(FName Id, FName Leader)
{
	const int32 Index = Picked.Find(Id);
	if (Index != INDEX_NONE)
	{
		Picked.RemoveAt(Index);
		return true;
	}
	if (Id == Leader || Id == FName()) { return false; }
	if (Picked.Num() >= TeamRules::NumHelpers)
	{
		// Den man spiller, opptar ingen plass.
		if (Picked.Find(Leader) == INDEX_NONE) { return false; }
		Picked.RemoveAt(Picked.Find(Leader));
	}
	Picked.Add(Id);
	return true;
}

TArray<FName> FTeamPick::GetHelpers(FName Leader) const
{
	TArray<FName> Helpers;
	for (const FName& Id : Picked)
	{
		if (!(Id == Leader)) { Helpers.Add(Id); }
	}
	return Helpers;
}
