#include "AwakeningProgress.h"

#include "../HordeRoster.h"
#include "../Shop/HordeProgress.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

int32 AwakeningProgress::GetCompleted(const UObject* WorldContext, FName Figure, EHordeElement Element)
{
	static const bool bAll = FParse::Param(FCommandLine::Get(), TEXT("HordeAwakening"));
	if (bAll) { return AwakeningRules::RunsNeeded; }
	const UHordeProgress* Progress = UHordeProgress::Get(WorldContext);
	return Progress ? Progress->GetRecords().GetCompleted(Figure, Element) : 0;
}

FHordeAwakening AwakeningProgress::Get(const UObject* WorldContext, FName Figure)
{
	return AwakeningRules::Get(Figure, [WorldContext, Figure](EHordeElement Element) { return GetCompleted(WorldContext, Figure, Element); });
}
