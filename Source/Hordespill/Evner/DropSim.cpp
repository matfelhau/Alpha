#include "DropSim.h"

void FDropSim::Reset()
{
	Chain = 0;
	LastBeat = 0;
}

EDropPress FDropSim::Press(const FBeatClock& Clock)
{
	const float Late = Clock.GetAge();
	const float Early = Clock.GetTimeToNext();
	const int64 Nearest = Early < Late ? Clock.GetBeat() + 1 : Clock.GetBeat();
	if (FMath::Min(Late, Early) > Settings.Window)
	{
		Chain = 0;
		return EDropPress::Miss;
	}
	if (Nearest <= LastBeat) { return EDropPress::Again; }
	LastBeat = Nearest;
	Chain = FMath::Min(Chain + 1, Settings.MaxChain);
	return EDropPress::Hit;
}

bool FDropSim::Step(float DeltaSeconds, const FBeatClock& Clock)
{
	// Det siste slaget det er for sent aa treffe.
	const int64 Closed = Clock.GetAge() > Settings.Window ? Clock.GetBeat() : Clock.GetBeat() - 1;
	if (Closed <= LastBeat) { return false; }
	LastBeat = Closed;
	// I et saa langt hakk fikk hun aldri sjansen til aa trykke, og da holder kjeden.
	if (Chain == 0 || DeltaSeconds > 2.f * Settings.Window) { return false; }
	Chain = 0;
	return true;
}
