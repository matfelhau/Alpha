#pragma once

#include "CoreMinimal.h"
#include "../Fiender/EnemyKinds.h"

struct FRushRecord;
struct FRushResult;
class FRushSim;

/** Det sidene for Boss Rush viser. Fylles i StorySource, og tegnes i RushDrawing. */

struct FRushBossView
{
	/** Navnet i rekordene, som ogsaa er navnet paa bildet. */
	FName Key;
	FString Name;
	/** 0 naar hun ikke er slaatt i modusen. */
	float Best = 0.f;
	/** En boss spilleren ikke har moett, er ikke med i runden, og roepes ikke. */
	bool bMet = false;
};

struct FRushView
{
	TArray<FRushBossView> Bosses;
	/** Beste runde, eller 0. */
	float Best = 0.f;

	static FRushView Make(const TArray<EHordeKind>& Met, const FRushRecord& Record);
};

struct FRushDoneRow
{
	FName Key;
	FString Name;
	/** 0 naar runden var over foer hun kom. */
	float Seconds = 0.f;
	/** Beste tid foer denne runden, eller 0. */
	float Before = 0.f;
	bool bDefeated = false;

	bool IsBest() const { return bDefeated && (Before <= 0.f || Seconds < Before); }
	/** Det som staar under tiden. */
	FString GetLine() const;
};

struct FRushDoneView
{
	TArray<FRushDoneRow> Rows;
	float Total = 0.f;
	/** Beste runde med like mange bosser foer denne, eller 0. */
	float Before = 0.f;
	int32 Starlight = 0;
	bool bCleared = false;
	bool bNewBest = false;

	static FRushDoneView Make(const FRushResult& Result, int32 Earned);
	int32 CountDefeated() const;
	FString GetTitle() const;
	/** Ved siden av den samlede tiden. */
	FString GetTotalLine() const;
};

enum class ERushRow : uint8 { Waiting, Fighting, Defeated };

/** Bossene og tidene mens runden er i gang. */
struct FRushRunView
{
	/** Saa mange faar plass. Er det flere, foelger listen kampen. */
	static constexpr int32 MostRows = 4;

	struct FRow
	{
		FString Name;
		float Seconds = 0.f;
		ERushRow State = ERushRow::Waiting;
	};
	TArray<FRow> Rows;

	static FRushRunView Make(const FRushSim& Sim);
};
