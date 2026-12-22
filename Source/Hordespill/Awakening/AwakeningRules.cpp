#include "AwakeningRules.h"

#include "../GameText.h"
#include "../HordeRoster.h"

TConstArrayView<FAwakeningRow> AwakeningRules::GetRows(FName Figure)
{
	static const FAwakeningRow Aurora[] = {
		{ EHordeElement::Fire, GameText::KindredFlame, GameText::KindredFlameText, &FHordeAwakening::bKindredFlame },
		{ EHordeElement::Sound, GameText::FourthBeat, GameText::FourthBeatText, &FHordeAwakening::bFourthBeat },
		{ EHordeElement::Bloom, GameText::BurstBloom, GameText::BurstBloomText, &FHordeAwakening::bBurstBloom },
	};
	return Figure == TEXT("aurora") ? TConstArrayView<FAwakeningRow>(Aurora) : TConstArrayView<FAwakeningRow>();
}

FHordeAwakening AwakeningRules::Get(FName Figure, TFunctionRef<int32(EHordeElement)> Completed)
{
	FHordeAwakening Result;
	for (const FAwakeningRow& Row : GetRows(Figure)) { Result.*Row.Turns = IsAwake(Completed(Row.Element)); }
	return Result;
}
