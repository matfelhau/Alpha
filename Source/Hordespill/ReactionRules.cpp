#include "ReactionRules.h"

#include "ElementEffects.h"

TConstArrayView<FReactionRow> ReactionRules::GetTable()
{
	static const FReactionRow Table[] = {
		{ EHordeEffect::Burning, EHordeEffect::Rooted, EHordeReaction::Wildfire },
		{ EHordeEffect::Burning, EHordeEffect::Soaked, EHordeReaction::Steam },
	};
	return Table;
}

EHordeReaction ReactionRules::Find(EHordeEffect A, EHordeEffect B)
{
	for (const FReactionRow& Row : GetTable())
	{
		if ((Row.First == A && Row.Second == B) || (Row.First == B && Row.Second == A)) { return Row.Reaction; }
	}
	return EHordeReaction::None;
}
