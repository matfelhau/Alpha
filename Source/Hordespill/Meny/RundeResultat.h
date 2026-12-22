#pragma once

#include "CoreMinimal.h"
#include "RundeBygg.h"
#include "RundeLogg.h"
#include "RundeTreff.h"
#include "RundeVisning.h"

class AHordeGameMode;
class UHordeUpgrades;

/** Hvor mye av skaden en ting gjorde. */
struct FRundeAndel
{
	FString Name;
	int32 Percent = 0;
	double Amount = 0.0;
};

/** Runden saa langt. Leses en gang, naar den pauses og naar den er over, saa det staar stille mens skjermen vises. */
struct FRundeResultat
{
	float Time = 0.f;
	/** Den lengste runden foer denne. 0 = ingen, og da vises den ikke. */
	float BestTime = 0.f;
	int32 Level = 1;
	int32 Kills = 0;
	/** Flest drap uten pause. */
	int32 BestStreak = 0;
	EHordeElement Element = EHordeElement::Fire;
	/** Bossene som ble slaatt. Den samme flere ganger staar en gang, med antall. */
	TArray<FString> Bosses;
	TArray<FRundePowerup> Powerups;
	TArray<FRundeAndel> Damage;
	FRundeDoed Death;
	/** Spilleren avsluttet runden selv. Da er Death tom. */
	bool bEndedEarly = false;
	TArray<FRundeByggrad> Build;
	/** Som Ember Storm, etter kortene. */
	FString BuildName;
	FRundeLogg Log;
};

namespace RundeResultat
{
	/** Stoerst foerst, og hele prosenter som alltid blir 100 til sammen. Det som ikke gjorde minst en prosent, er ikke med. */
	HORDESPILL_API TArray<FRundeAndel> GetShares(const TArray<TPair<FString, double>>& Damage);
	/** «The Bellwether x2», i rekkefoelgen de foerst falt. */
	HORDESPILL_API TArray<FString> Group(const TArray<FString>& Names);

	/** Kortene spilleren har, uten dem som ikke har nivaaer. */
	TArray<FRundePowerup> GetPowerups(const UHordeUpgrades* Upgrades, EHordeElement Element);
	FRundeResultat Read(const AHordeGameMode& GameMode);
}
