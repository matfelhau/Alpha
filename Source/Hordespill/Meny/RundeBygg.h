#pragma once

#include "CoreMinimal.h"
#include "../HordeRoster.h"
#include "../Upgrades/UpgradeSim.h"
#include "Templates/Function.h"

struct FRundeResultat;
namespace RundeTegning { struct FPen; }

/** En linje i Your build: det kortene og vaapenet har gjort med en av egenskapene. */
struct FRundeByggrad
{
	FName Icon;
	FString Name;
	/** 1 = som ved start. */
	float Factor = 1.f;
	/** Verdien ved start og naa. Tomme for det som er ulikt fra angrep til angrep. */
	FString Before;
	FString Now;
	/** Nivaaene fra kortene. */
	int32 Level = 0;
	int32 MaxLevel = 0;
	bool bElement = false;

	bool IsChanged() const { return Level > 0 || !FMath::IsNearlyEqual(Factor, 1.f, 0.005f); }
};

namespace RundeBygg
{
	/** Det som er endret, staar foerst. */
	HORDESPILL_API TArray<FRundeByggrad> GetRows(const FUpgradeFactors& Factors, TFunctionRef<int32(EHordeUpgrade)> GetTaken, EHordeElement Element, const FHordeCharacterStats& Character = FHordeCharacterStats());
	/** Skade per sekund, med en desimal under 10. */
	HORDESPILL_API FString PerSecond(double Damage, float Seconds);
	/** Panelet til hoeyre i pausen. */
	void Draw(const RundeTegning::FPen& Pen, const FRundeResultat& Result);
}
