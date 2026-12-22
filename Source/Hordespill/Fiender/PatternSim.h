#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

class FHordeSim;

/** Shifting Horde: maatene en stor gruppe kan komme paa. */
enum class EHordePattern : uint8
{
	/** Hele veien rundt spilleren, med en aapning. */
	Ring,
	/** En smal rekke fra ett sted. */
	Stream,
	/** Tette klynger fra flere kanter. */
	Clusters,
	Count
};

enum class EPatternPhase : uint8
{
	Wait,
	/** Varselet vises, ingen har kommet ennaa. */
	Warn,
	/** Fiendene slipper inn. */
	Release,
	/** Den vanlige stroemmen holder helt eller nesten pause. */
	Breather
};

/** Alle tallene er forslag. */
namespace PatternTuning
{
	/** Foerste moenster, etter at Skitter er vist fram alene. */
	inline constexpr float FirstTime = 55.f;
	/** Fra pustepausen er over til neste varsel. */
	inline constexpr float LeastPause = 18.f;
	inline constexpr float MostPause = 26.f;
	inline constexpr float WarnTime = 2.5f;
	inline constexpr float BreatherTime = 6.f;
	/** Saa stor del av den vanlige stroemmen kan slippe inn i pustepausen, naar moensteret var for lite til aa erstatte den. */
	inline constexpr float MostInBreather = 0.5f;
	/** Alt skal ha kommet inn saa lenge foer en boss. */
	inline constexpr float BeforeBoss = 12.f;
	inline constexpr float AfterBoss = 10.f;

	/** Like mange som den vanlige stroemmen ville gitt i pustepausen, og litt til. */
	inline constexpr float CountScale = 1.3f;
	inline constexpr int32 LeastCount = 36;
	inline constexpr int32 MostCount = 120;

	/** Utenfor bildet, som resten av horden. */
	inline constexpr float Distance = 1500.f;
	/** Ingen slippes inn naermere spilleren enn dette. */
	inline constexpr float LeastDistance = 900.f;

	/** Aapningen i ringen, i radianer (80 grader). */
	inline constexpr float RingOpening = 1.396f;
	inline constexpr float RingSpacing = 95.f;
	/** Saa lenge vises aapningen etter at ringen har kommet. */
	inline constexpr float RingShowTime = 1.5f;

	inline constexpr int32 StreamWidth = 4;
	inline constexpr int32 StreamMost = 72;
	inline constexpr float StreamRowTime = 0.35f;

	inline constexpr int32 NumClusters = 4;
	/** Minste vinkel mellom to klynger. */
	inline constexpr float ClusterApart = 0.9f;
}

/** Det tegningen trenger. */
struct FPatternView
{
	EHordePattern Kind = EHordePattern::Count;
	EPatternPhase Phase = EPatternPhase::Wait;
	/** Hvor langt i varselet, 0..1. */
	float Progress = 0.f;
	/** Ring: midten av aapningen, sett fra spilleren. */
	float Opening = 0.f;
	/** Stream og Clusters: retningene de kommer fra, sett fra spilleren. */
	float Angles[PatternTuning::NumClusters] = {};
	int32 NumAngles = 0;

	bool IsShown() const { return Phase == EPatternPhase::Warn || Phase == EPatternPhase::Release; }
};

/** Bestemmer naar horden kommer i moenstre, og hvor. Fiendene selv er vanlige Gloamling i FHordeSim. Ren C++. XY i cm. */
class FPatternSim
{
public:
	explicit FPatternSim(int32 Seed = 1) { Reset(Seed); }

	void Reset(int32 Seed);
	/** Bare dette moensteret, foerste gang saa mange sekunder ut i runden. Gjelder ogsaa etter Reset. */
	void Force(EHordePattern Kind, float Seconds);
	/** En gang per bilde mens runden er i gang. BossTime er naar i runden neste boss kommer, og brukes ikke naar bBoss er satt. */
	void Step(float RunTime, const FVector2f& Player, bool bBoss, float BossTime, FHordeSim& Sim);

	const FPatternView& GetView() const { return View; }
	/** Hvor mye av den vanlige stroemmen som skal komme inn naa. */
	float GetSpawnScale() const { return View.Phase == EPatternPhase::Breather ? BreatherScale : 1.f; }

	/** Antall fiender i et moenster som kommer saa langt ut i runden. */
	static int32 CountAt(float RunTime);
	/** Hvor mange den vanlige stroemmen slipper inn i loepet av en pustepause. */
	static int32 MissedAt(float RunTime);

private:
	void Start(const FVector2f& Player);
	void Release(float RunTime, const FVector2f& Player, FHordeSim& Sim);
	void ReleaseRing(const FVector2f& Player, FHordeSim& Sim);
	void ReleaseRow(const FVector2f& Player, FHordeSim& Sim);
	void ReleaseClusters(const FVector2f& Player, FHordeSim& Sim);
	EHordePattern PickKind();
	float PickAngle(const FVector2f& Player);
	bool Add(const FVector2f& Point, const FVector2f& Player, FHordeSim& Sim);

	FPatternView View;
	FRandomStream Random;
	/** Naar fasen vi er i, er over. */
	float PhaseEnd = 0.f;
	int32 CountLeft = 0;
	/** Hvor mange moensteret slapp inn. */
	int32 Added = 0;
	/** Stroemmen i pustepausen. 0 saa lenge moensteret var stort nok til aa erstatte den, saa runden faar like mange fiender som foer. */
	float BreatherScale = 0.f;
	/** Stream: stedet rekken kommer fra, retningen mot spilleren da den startet, og naar neste rad kommer. */
	FVector2f Mouth = FVector2f(0.f, 0.f);
	FVector2f Along = FVector2f(1.f, 0.f);
	float NextRow = 0.f;

	/** Alle tre kommer en gang foer noen gjentas. */
	EHordePattern Bag[static_cast<int32>(EHordePattern::Count)] = {};
	int32 BagLeft = 0;
	EHordePattern Forced = EHordePattern::Count;
	float FirstTime = PatternTuning::FirstTime;
};
