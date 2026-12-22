#pragma once

#include "CoreMinimal.h"
#include "../BeatClock.h"

/** Alle tallene til Drop, Q-evnen til Lyric. */
struct FDropSettings
{
	/** Saa langt fra slaget et trykk fortsatt er paa takten. Et slag varer 0,55 sekunder. */
	float Window = 0.13f;
	/** Flere treff holder kjeden, men gjoer den ikke sterkere. */
	int32 MaxChain = 8;
	/** Legges til for hvert ledd: aatte ledd gir 1 + 8 * 0,125 = dobbel skade. */
	float DamagePerLink = 0.125f;
	float AreaPerLink = 0.05f;
};

enum class EDropPress : uint8
{
	Hit,
	/** Utenfor takten. Kjeden er brutt. */
	Miss,
	/** Slaget er alt truffet, saa et dobbelttrykk gjoer ingenting. */
	Again,
};

/** Kjeden til Drop. Leser FBeatClock, saa den staar stille i pause og er lik ved alle bildefrekvenser. */
class FDropSim
{
public:
	explicit FDropSim(const FDropSettings& InSettings = FDropSettings()) : Settings(InSettings) {}

	/** Sammen med FBeatClock::Reset. */
	void Reset();
	/** Doemmer trykket mot det naermeste slaget. Det kan ha kommet naar som helst i bildet, saa hele DeltaSeconds trekkes fra. */
	EDropPress Press(const FBeatClock& Clock, float DeltaSeconds = 0.f);
	/** En gang per bilde, etter trykkene. Bryter kjeden naar et slag gikk forbi uten trykk. true i bildet den brytes. */
	bool Step(float DeltaSeconds, const FBeatClock& Clock);

	int32 GetChain() const { return Chain; }
	float GetDamage() const { return 1.f + Settings.DamagePerLink * Chain; }
	float GetArea() const { return 1.f + Settings.AreaPerLink * Chain; }
	/** 0..1, hvor full kjeden er. */
	float GetShare() const { return static_cast<float>(Chain) / Settings.MaxChain; }
	bool IsFull() const { return Chain >= Settings.MaxChain; }
	const FDropSettings& GetSettings() const { return Settings; }

private:
	FDropSettings Settings;
	int32 Chain = 0;
	/** Det siste slaget som er truffet eller gitt opp. */
	int64 LastBeat = 0;
};
