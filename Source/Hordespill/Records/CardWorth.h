#pragma once

#include "CoreMinimal.h"
#include "../Upgrades/UpgradeSim.h"

/** Skaden i runden til naa, delt etter hva kortene virker paa. */
struct FDamageSplit
{
	/** Angrep og evner, ogsaa fra hjelperne. */
	double Attacks = 0.0;
	/** Sporet slaar i sin egen takt, saa Tempo gjoer ingenting med det. */
	double Trail = 0.0;
	/** Det elementene gjoer etterpaa. */
	double Effects = 0.0;
};

/**
 * Hvor mye av skaden hvert kort sto for: det som ikke hadde kommet uten det. Bare nivaaene spilleren hadde da skaden ble gjort, teller.
 * To kort som styrker hverandre, kan begge regne med den samme skaden. Ren C++, saa den kan testes alene.
 */
class HORDESPILL_API FCardWorth
{
public:
	/** Andelen av skaden kortet virker paa. Reach er et forsiktig anslag, for ingen vet hvem et mindre angrep hadde truffet. 0 for kort uten skade. */
	static double GetPart(EHordeUpgrade Card, int32 Level);

	void Reset() { *this = FCardWorth(); }
	/** Kalles en gang per bilde. Levels har en plass per EHordeUpgrade. */
	void Update(const FDamageSplit& Now, TConstArrayView<int32> Levels);
	double Get(EHordeUpgrade Card) const { return Sums[static_cast<int32>(Card)]; }

private:
	FDamageSplit Last;
	double Sums[static_cast<int32>(EHordeUpgrade::Count)] = {};
};
