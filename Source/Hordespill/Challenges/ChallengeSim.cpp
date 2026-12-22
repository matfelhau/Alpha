#include "ChallengeSim.h"

void FChallenges::Set(EChallenge Rule, bool bOn)
{
	if (Rule >= EChallenge::Count) { return; }
	Chosen = bOn ? Chosen | GetBit(Rule) : Chosen & ~GetBit(Rule);
}

int32 FChallenges::GetBonus() const
{
	int32 Sum = 0;
	for (int32 Index = 0; Index < ChallengeRules::Num; ++Index)
	{
		if (Has(static_cast<EChallenge>(Index))) { Sum += ChallengeRules::Bonus[Index]; }
	}
	return Sum;
}
