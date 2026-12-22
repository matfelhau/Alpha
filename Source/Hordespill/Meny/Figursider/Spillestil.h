#pragma once

#include "Figurside.h"

/** Ett av de tre stegene i spillestilen. */
struct FSpilletrinn
{
	FName Ability;
	/** Hva man gjoer, i noen faa ord. */
	FString Text;
	/** Navnet paa evnen. */
	FString AbilityName;
};

namespace Spillestil
{
	inline constexpr int32 NumSteps = 3;
	/** Rekkefoelgen man gjoer det i, for figurene som er skrevet. Tom for andre. Uten navn paa evnene. */
	HORDESPILL_API TArray<FSpilletrinn> Find(FName Figure);
}

/** Play Style: tre bilder fra spillet viser hvordan figuren spilles. */
class HORDESPILL_API FSpillestilside : public FFigurside
{
public:
	FSpillestilside(const FSidefigur& InFigure, const TArray<FSpilletrinn>& InSteps) : Figure(InFigure), Steps(InSteps) {}

	virtual void Draw(const RundeTegning::FPen& Pen) const override;
	/** Bildet som er lyst opp naa. De tar tur, i rekkefoelgen man gjoer det. */
	int32 GetLit() const;

private:
	FSidefigur Figure;
	TArray<FSpilletrinn> Steps;
};
