#include "RunTalents.h"

#include "../HordeRoster.h"
#include "../Shop/HordeProgress.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TalentSim.h"

int32 RunTalents::GetLevel(const UObject* WorldContext, FName Ability)
{
	const UHordeSelection* Selection = UHordeSelection::Get(WorldContext);
	if (!Selection || Ability.IsNone()) { return 1; }
	const FHordeCharacter& Player = Selection->GetSelected();
	const int32 Own = Player.Abilities.IndexOfByKey(Ability);
	FString Forced;
	if (Own != INDEX_NONE && FParse::Value(FCommandLine::Get(), TEXT("HordeTalents="), Forced, false))
	{
		TArray<FString> Levels;
		Forced.ParseIntoArray(Levels, TEXT(","));
		return Levels.IsValidIndex(Own) ? FMath::Clamp(FCString::Atoi(*Levels[Own]), 1, TalentRules::MaxLevel) : 1;
	}
	const UHordeProgress* Progress = UHordeProgress::Get(WorldContext);
	if (!Progress) { return 1; }
	if (Own != INDEX_NONE) { return Progress->GetTalents().GetLevel(Player.Id, Own); }
	for (const FName& Id : Selection->GetHelpers())
	{
		const FHordeCharacter* Helper = UHordeRoster::Get().Find(Id);
		const int32 Place = Helper ? Helper->Abilities.IndexOfByKey(Ability) : INDEX_NONE;
		if (Place != INDEX_NONE) { return Progress->GetTalents().GetLevel(Id, Place); }
	}
	return 1;
}
