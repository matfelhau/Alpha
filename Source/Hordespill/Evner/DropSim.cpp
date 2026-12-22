#include "DropSim.h"

void FDropSim::Reset()
{
	Chain = 0;
	LastBeat = 0;
	ForgivenBeat = -1;
	bForgiven = false;
}

bool FDropSim::Forgive(int64 Beat)
{
	if (Chain == 0) { return false; }
	if (Beat == ForgivenBeat) { return true; }
	if (!Settings.bForgive || bForgiven) { return false; }
	bForgiven = true;
	ForgivenBeat = Beat;
	LastBeat = FMath::Max(LastBeat, Beat);
	return true;
}

EDropPress FDropSim::Press(const FBeatClock& Clock, float DeltaSeconds)
{
	const float Late = FMath::Max(0.f, Clock.GetAge() - DeltaSeconds);
	const float Early = Clock.GetTimeToNext();
	const int64 Nearest = Early < Late ? Clock.GetBeat() + 1 : Clock.GetBeat();
	if (FMath::Min(Late, Early) > Settings.Window)
	{
		if (Forgive(Nearest)) { return EDropPress::Forgiven; }
		Chain = 0;
		return EDropPress::Miss;
	}
	if (Nearest <= LastBeat) { return EDropPress::Again; }
	LastBeat = Nearest;
	bForgiven = false;
	Chain = FMath::Min(Chain + 1, Settings.MaxChain);
	return EDropPress::Hit;
}

bool FDropSim::Step(float DeltaSeconds, const FBeatClock& Clock)
{
	// I et saa langt hakk fikk hun aldri sjansen til aa trykke, og da holder kjeden.
	const bool bHitch = DeltaSeconds > 2.f * Settings.Window;
	const float Late = bHitch ? Clock.GetAge() : Clock.GetAge() - DeltaSeconds;
	// Det siste slaget det er for sent aa treffe.
	const int64 Closed = Late > Settings.Window ? Clock.GetBeat() : Clock.GetBeat() - 1;
	if (Closed <= LastBeat) { return false; }
	LastBeat = Closed;
	if (Chain == 0 || bHitch || Forgive(Closed)) { return false; }
	Chain = 0;
	return true;
}
