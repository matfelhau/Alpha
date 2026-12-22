#pragma once

#include "CoreMinimal.h"
#include "MenyInnstillinger.h"

/** Quick Settings i pausen: hvilken rad som er markert, og hva hver rad gjoer. Lagringen er i SHurtigValg. */
struct HORDESPILL_API FHurtigValg
{
	static constexpr int32 NumRows = 4;
	/** Musikk, lyder, risting og skadetall, ovenfra og ned. */
	static EMenyinnstilling GetRow(int32 Index);

	/** Fra listen i pausen og inn i panelet, og tilbake. */
	void Enter() { Marked = 0; }
	void Leave() { Marked = INDEX_NONE; }
	bool IsInside() const { return Marked != INDEX_NONE; }
	/** Stopper i endene. */
	void Move(int32 Step);
	int32 GetMarked() const { return Marked; }

	/** Et steg paa den markerte raden. Skadetallene slaas paa til hoeyre og av til venstre. */
	void Change(FMenyInnstillinger& Settings, int32 Step);
	/** Av, og tilbake til det spilleren hadde. Big hits blir ikke til All. */
	void Toggle(FMenyInnstillinger& Settings);

private:
	int32 Marked = INDEX_NONE;
	EMenyskadetall Shown = EMenyskadetall::All;
};
