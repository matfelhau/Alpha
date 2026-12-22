#pragma once

#include "CoreMinimal.h"
#include "../Fiender/EnemyKinds.h"

/** Historien: kapitlene, rundene, tallene og replikkene. Alt som bare er tall, steder og tekst, staar i StoryData.cpp. */

enum class EStoryGoal : uint8
{
	/** Hold ut til tiden er ute. */
	Survive,
	/** Naa fram til stedene, ett om gangen, foer tiden er ute. */
	Reach,
	/** Klipp traadene. Alle er framme fra start, i valgfri rekkefoelge. */
	Cut,
	/** Slaa bossen. */
	Boss
};

/** Den tredje stjernen. Runder som varer en fast tid, kan ikke ha en for tid. */
enum class EStoryStar : uint8 { Time, Kills };

/** Stjernene til en runde, som biter. Lagret paa disk, saa tallene kan ikke byttes. */
namespace StoryStars
{
	inline constexpr int32 Cleared = 1;
	inline constexpr int32 NoFall = 2;
	/** Tid eller drap, se EStoryStar. */
	inline constexpr int32 Third = 4;
	inline constexpr int32 All = Cleared | NoFall | Third;
	inline constexpr int32 PerRun = 3;

	inline int32 Count(int32 Stars) { return (Stars & Cleared ? 1 : 0) + (Stars & NoFall ? 1 : 0) + (Stars & Third ? 1 : 0); }
}

struct FStoryLine
{
	/** Id i figurlisten. */
	const TCHAR* Speaker = TEXT("");
	const TCHAR* Text = TEXT("");
};

struct FStoryRun
{
	/** Lagret paa disk, kan ikke byttes. */
	const TCHAR* Id = TEXT("");
	const TCHAR* Name = TEXT("");
	/** Linjen om maalet. */
	const TCHAR* Goal = TEXT("");
	EStoryGoal Kind = EStoryGoal::Survive;
	/** Omtrent saa lenge varer runden. Bare til visning. */
	int32 Minutes = 0;
	/** Survive: saa lenge maa man holde ut. Ellers fristen, eller 0 naar det ikke er noen. */
	float Seconds = 0.f;

	EStoryStar Star = EStoryStar::Time;
	/** Klart innen saa mange sekunder, eller med minst saa mange drap. */
	float StarSeconds = 0.f;
	int32 StarKills = 0;

	/** Reach og Cut. XY i cm, med spilleren i origo fra start. */
	TArray<FVector2f> Places;
	float Radius = 260.f;
	/** Sekunder i ringen for hvert sted. */
	float HoldTime = 0.f;
	/** Reach: pausen foer neste sted viser seg, ogsaa foer det foerste. */
	float Pause = 0.f;
	/** Saa mye fortere horden vokser mens spilleren staar i en ring. */
	float Rush = 1.f;

	/** Boss: hvem, og hvor lenge etter start. */
	EHordeKind Boss = EHordeKind::Count;
	float BossSeconds = 0.f;

	/** Hoeyst fire replikker hver. */
	TArray<FStoryLine> Before;
	TArray<FStoryLine> After;
};

struct FStoryChapter
{
	/** Lagret paa disk, kan ikke byttes. */
	const TCHAR* Id = TEXT("");
	const TCHAR* Name = TEXT("");
	/** To linjer om kapitlet. */
	const TCHAR* About[2] = { TEXT(""), TEXT("") };
	/** Linjen naar kapitlet er ferdig. */
	const TCHAR* Ending = TEXT("");
	/** Id-en til figuren man faar, og Starlight, begge bare foerste gang kapitlet blir ferdig. */
	const TCHAR* Figure = TEXT("");
	int32 Starlight = 0;
	TArray<FStoryRun> Runs;
};

namespace StoryRules
{
	inline constexpr int32 MostLines = 4;
	/** Fra maalet er naadd til runden er over, saa det synes. Ingenting skader spilleren da. */
	inline constexpr float ClearedSeconds = 3.f;
	/** Utenfor ringen gaar framgangen sakte tilbake: saa mye av farten den vokser med. */
	inline constexpr float Slip = 0.25f;
	/** Foerste gang spilleren faller i en runde, reiser hun seg med saa mye av fullt liv, og er usaarbar saa lenge. */
	inline constexpr float GetUpHealth = 0.5f;
	inline constexpr float GetUpSeconds = 2.f;
}

namespace StoryData
{
	HORDESPILL_API const TArray<FStoryChapter>& GetChapters();
	/** null naar den ikke finnes. */
	HORDESPILL_API const FStoryChapter* FindChapter(int32 Chapter);
	HORDESPILL_API const FStoryRun* FindRun(int32 Chapter, int32 Run);
}
