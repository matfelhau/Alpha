#pragma once

#include "CoreMinimal.h"

/** Sporene. Filene lages av Verktoy/lag_musikk.py. */
enum class EMusikk : uint8
{
	None,
	Menu,
	Run,
	/** Samme sang som Run, takt for takt, men tettere. */
	RunHigh,
	Boss,
	Count
};

namespace MusikkRules
{
	/** Saa mange levende fiender gir den tette utgaven, og under Low gaar den tilbake. */
	inline constexpr int32 HighAlive = 140;
	inline constexpr int32 LowAlive = 80;
	/** Saa lenge maa det vare foer den bytter, saa den ikke hopper fram og tilbake. */
	inline constexpr float HighAfter = 2.f;
	inline constexpr float LowAfter = 8.f;
	/** Bossmusikken blir haengende litt, saa det er plass til at bossen faller. */
	inline constexpr float BossTail = 3.f;
	/** Pause, kort og kister. */
	inline constexpr float HeldVolume = 0.45f;
	/** Samme sang glir over. Ellers kommer det nye sporet rett paa, mens det gamle toner ut. */
	inline constexpr float SameSongFade = 1.2f;
	inline constexpr float ChangeFade = 0.8f;
	inline constexpr float StopFade = 1.5f;
	inline constexpr float VolumeFade = 0.25f;
	inline constexpr double BeatsPerMinute = 110.0;
	/** Hoeyst saa mye fortere eller saktere gaar takten i spillet mens den tar igjen musikken. */
	inline constexpr double MaxCatchUp = 0.1;
}

/** Det musikken trenger aa vite om spillet i ett bilde. */
struct FMusikkBilde
{
	/** Tittel, menyene og kamerareisen inn. */
	bool bBeforeRun = false;
	/** Resultatet, eller en side man aapnet derfra. */
	bool bResult = false;
	/** Spilleren er doed. */
	bool bRunOver = false;
	/** Runden staar stille for pause, kort eller kiste. */
	bool bHeld = false;
	/** Varslet eller i live. */
	bool bBoss = false;
	int32 Alive = 0;
};

/** Velger sporet. Ren C++. */
class HORDESPILL_API FMusikkRegler
{
public:
	/** Filnavnet, eller null for None. */
	static const TCHAR* GetName(EMusikk Track);
	static bool IsSameSong(EMusikk A, EMusikk B);
	/** Lengden paa en runde i ringen. Fila skal vaere akkurat saa lang. */
	static double GetLoopSeconds(EMusikk Track);

	/** DeltaSeconds i ekte tid. Tellerne staar stille mens runden gjoer det. */
	EMusikk Step(const FMusikkBilde& Now, float DeltaSeconds);
	static float GetVolume(const FMusikkBilde& Now) { return Now.bHeld ? MusikkRules::HeldVolume : 1.f; }

	/**
	 * Hvor fort FBeatClock skal gaa for aa komme paa slaget igjen. Begge er talt i slag, og bare broekdelen teller.
	 * 1 naar de er enige.
	 */
	static double GetBeatRate(double ClockBeats, double MusicBeats);

private:
	float Crowded = 0.f;
	float Calm = 0.f;
	float SinceBoss = 0.f;
	bool bHigh = false;
	bool bBossSong = false;
};
