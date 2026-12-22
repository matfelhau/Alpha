#include "MusikkRegler.h"

const TCHAR* FMusikkRegler::GetName(EMusikk Track)
{
	switch (Track)
	{
	case EMusikk::Menu: return TEXT("music_menu");
	case EMusikk::Run: return TEXT("music_run");
	case EMusikk::RunHigh: return TEXT("music_run_high");
	case EMusikk::Boss: return TEXT("music_boss");
	default: return nullptr;
	}
}

double FMusikkRegler::GetLoopSeconds(EMusikk Track)
{
	const int32 Bars = Track == EMusikk::Run || Track == EMusikk::RunHigh ? 48 : 32;
	return Bars * 4 * 60.0 / MusikkRules::BeatsPerMinute;
}

bool FMusikkRegler::IsSameSong(EMusikk A, EMusikk B)
{
	auto InRun = [](EMusikk Track) { return Track == EMusikk::Run || Track == EMusikk::RunHigh; };
	return A == B || (InRun(A) && InRun(B));
}

EMusikk FMusikkRegler::Step(const FMusikkBilde& Now, float DeltaSeconds)
{
	if (Now.bBeforeRun || Now.bResult || Now.bRunOver)
	{
		// Neste runde begynner rolig.
		*this = FMusikkRegler();
		// Stille mens hun faller, saa resultatet faar menymusikken.
		return Now.bBeforeRun || Now.bResult ? EMusikk::Menu : EMusikk::None;
	}
	const float Delta = Now.bHeld ? 0.f : FMath::Max(0.f, DeltaSeconds);

	SinceBoss = Now.bBoss ? 0.f : SinceBoss + Delta;
	bBossSong = Now.bBoss || (bBossSong && SinceBoss < MusikkRules::BossTail);

	Crowded = Now.Alive >= MusikkRules::HighAlive ? Crowded + Delta : 0.f;
	Calm = Now.Alive < MusikkRules::LowAlive ? Calm + Delta : 0.f;
	if (Crowded >= MusikkRules::HighAfter) { bHigh = true; }
	else if (Calm >= MusikkRules::LowAfter) { bHigh = false; }

	return bBossSong ? EMusikk::Boss : bHigh ? EMusikk::RunHigh : EMusikk::Run;
}

double FMusikkRegler::GetBeatRate(double ClockBeats, double MusicBeats)
{
	// Naermeste vei, saa klokken aldri er mer enn et halvt slag unna.
	double Behind = FMath::Frac(MusicBeats - ClockBeats);
	if (Behind >= 0.5) { Behind -= 1.0; }
	return 1.0 + FMath::Clamp(Behind * 2.0, -MusikkRules::MaxCatchUp, MusikkRules::MaxCatchUp);
}
