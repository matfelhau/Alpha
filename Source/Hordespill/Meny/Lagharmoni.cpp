#include "Lagharmoni.h"

#include "../ElementEffects.h"
#include "../HordeRoster.h"
#include "../ReactionRules.h"

namespace
{
	struct FLoenn
	{
		const TCHAR* Ability;
		EHordeElement Element;
		const TCHAR* Title;
		const TCHAR* Text;
	};

	/** Evner som bruker effekten til alle paa laget, ikke bare sin egen. */
	const FLoenn Payoffs[] =
	{
		{ TEXT("Flashpoint"), EHordeElement::Fire, TEXT("Shared Flames"), TEXT("More Burning enemies for Flashpoint") },
		{ TEXT("Harvest"), EHordeElement::Bloom, TEXT("Shared Garden"), TEXT("More flowers for Harvest") },
		{ TEXT("GoldenHour"), EHordeElement::Bloom, TEXT("Shared Garden"), TEXT("More flowers for Golden Hour") },
		{ TEXT("FirstFrost"), EHordeElement::Water, TEXT("Shared Rain"), TEXT("More Soaked enemies for First Frost") },
		{ TEXT("FinalPage"), EHordeElement::Ink, TEXT("Shared Ink"), TEXT("More Inked enemies for Final Page") },
	};

	bool CanUse(const FLagmedlem& Member, FName Ability) { return Member.Assist.IsNone() ? Member.Abilities.Contains(Ability) : Member.Assist == Ability; }

	bool FindBond(const FLagmedlem& A, const FLagmedlem& B, FLagbaand& Bond)
	{
		switch (ReactionRules::Find(EffectFor(A.Element), EffectFor(B.Element)))
		{
		case EHordeReaction::Wildfire:
			Bond.Title = TEXT("Wildfire");
			Bond.Text = TEXT("Burning and Rooted together set the garden on fire");
			return true;
		case EHordeReaction::Steam:
			Bond.Title = TEXT("Steam");
			Bond.Text = TEXT("Burning and Soaked together raise a scalding cloud");
			return true;
		default: break;
		}
		for (const FLoenn& Payoff : Payoffs)
		{
			const FName Ability(Payoff.Ability);
			if ((CanUse(A, Ability) && B.Element == Payoff.Element) || (CanUse(B, Ability) && A.Element == Payoff.Element))
			{
				Bond.Title = Payoff.Title;
				Bond.Text = Payoff.Text;
				return true;
			}
		}
		return false;
	}
}

TArray<FLagbaand> Lagharmoni::Find(const TArray<FLagmedlem>& Team)
{
	TArray<FLagbaand> Bonds;
	for (int32 First = 0; First < Team.Num(); ++First)
	{
		for (int32 Second = First + 1; Second < Team.Num(); ++Second)
		{
			FLagbaand Bond;
			Bond.First = First;
			Bond.Second = Second;
			if (FindBond(Team[First], Team[Second], Bond)) { Bonds.Add(Bond); }
		}
	}
	return Bonds;
}
