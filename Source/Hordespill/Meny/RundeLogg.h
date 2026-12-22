#pragma once

#include "CoreMinimal.h"

/** Et kort som ble tatt i runden. */
struct FRundeKortvalg
{
	float Time = 0.f;
	FName Icon;
	/** 0 naar kortet ikke ble valgt blant tre, f.eks. fra en kiste. */
	int32 Stars = 0;
	/** Foelger elementet, og faar fargen til det. */
	bool bElement = false;
};

struct FRundeBosskamp
{
	FString Name;
	float From = 0.f;
	float To = 0.f;
	bool bDefeated = false;
};

/** En stolpe i grafen: drapene mellom to tidspunkt. */
struct FRundeStolpe
{
	float From = 0.f;
	float To = 0.f;
	int32 Kills = 0;

	float GetPerMinute() const { return To > From ? Kills * 60.f / (To - From) : 0.f; }
};

/** Historien om en runde. Ren C++, og ett oppslag per rute uansett hvor stor horden er. */
class HORDESPILL_API FRundeLogg
{
public:
	/** Ny runde. Husker hvor lenge den forrige varte, hvis den ble spilt ferdig. */
	void Reset();
	/** Kills er alle i runden saa langt. LivingBoss er tom naar ingen boss lever. */
	void Update(float InTime, int32 InKills, const FVector2f& Place, const FString& LivingBoss);
	/** Kalles naar spilleren doer. */
	void Finish(float InTime, int32 InKills);
	void AddHit() { ++Hits; }
	void AddPick(FName Icon, int32 Stars, bool bElement) { Picks.Add({ Time, Icon, Stars, bElement }); }

	/** Hoeyst MaxCount stolper som dekker hele runden. Summen er alle drapene. */
	TArray<FRundeStolpe> GetKills(int32 MaxCount) const;
	const TArray<FRundeKortvalg>& GetPicks() const { return Picks; }
	const TArray<FRundeBosskamp>& GetBosses() const { return Bosses; }
	int32 GetHits() const { return Hits; }
	/** Meter. */
	float GetDistance() const { return static_cast<float>(Distance / 100.0); }
	float GetTime() const { return Time; }
	/** 0 naar ingen runde er spilt ferdig foer denne. */
	float GetPreviousTime() const { return PreviousTime; }

private:
	/** Sekunder mellom hver gang drapene noteres. */
	static constexpr float Step = 5.f;

	/** Drap til og med slutten av hvert steg. */
	TArray<int32> KillsAt;
	TArray<FRundeKortvalg> Picks;
	TArray<FRundeBosskamp> Bosses;
	FVector2f LastPlace = FVector2f(0.f, 0.f);
	bool bHasPlace = false;
	bool bBossAlive = false;
	bool bFinished = false;
	double Distance = 0.0;
	float Time = 0.f;
	float PreviousTime = 0.f;
	int32 Kills = 0;
	int32 Hits = 0;
};
