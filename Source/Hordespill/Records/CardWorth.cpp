#include "CardWorth.h"

double FCardWorth::GetPart(EHordeUpgrade Card, int32 Level)
{
	switch (Card)
	{
	case EHordeUpgrade::Power:
	case EHordeUpgrade::Tempo:
	case EHordeUpgrade::Reach:
	case EHordeUpgrade::Potency:
		return 1.0 - 1.0 / (1.0 + static_cast<double>(UpgradeRules::GetPerLevel(Card)) * FMath::Max(0, Level));
	default: return 0.0;
	}
}

void FCardWorth::Update(const FDamageSplit& Now, TConstArrayView<int32> Levels)
{
	const double Attacks = FMath::Max(0.0, Now.Attacks - Last.Attacks);
	const double Trail = FMath::Max(0.0, Now.Trail - Last.Trail);
	const double Effects = FMath::Max(0.0, Now.Effects - Last.Effects);
	Last = Now;
	for (int32 Index = 0; Index < FMath::Min(Levels.Num(), static_cast<int32>(EHordeUpgrade::Count)); ++Index)
	{
		if (Levels[Index] <= 0) { continue; }
		const EHordeUpgrade Card = static_cast<EHordeUpgrade>(Index);
		const double Reached = Card == EHordeUpgrade::Potency ? Effects : Card == EHordeUpgrade::Tempo ? Attacks : Attacks + Trail;
		Sums[Index] += Reached * GetPart(Card, Levels[Index]);
	}
}
