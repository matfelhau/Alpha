#pragma once

#include "CoreMinimal.h"
#include "../../HordeRoster.h"
#include "LagRegler.h"
#include "Styling/SlateBrush.h"

/** Et tegn paa kartet, som boss eller kiste. */
struct FKartmerke
{
	FName Icon;
	FLinearColor Tint = FLinearColor::White;
	FVector2f Place = FVector2f(0.f, 0.f);
};

/** Alt delene viser. Fylles av URundeLagSystem og tegnes av LagTegning.cpp. */
struct FRundeLagVisning
{
	int32 Streak = 0;
	/** 0 mens ankomsten til en boss fyller skjermen. Nedtellingen vises uansett. */
	float Quiet = 1.f;
	float StreakShown = 0.f;
	float StreakLeft = 0.f;
	float StreakPop = 0.f;

	/** 0 naar det ikke telles ned. */
	int32 Countdown = 0;
	float CountdownLeft = 0.f;

	TArray<FPlukkrad> Rows;

	/** Mye EXP paa en gang, mens tallet teller opp. */
	int32 Pull = 0;
	float PullShown = 0.f;
	float PullPop = 0.f;
	float PullSize = 1.f;

	bool bMap = false;
	FHordeKart Map;
	TArray<FKartmerke> Marks;

	EHordeElement Element = EHordeElement::Fire;
	FString Speaker;
	FString Line;
	float LineShown = 0.f;

	/** Hvit flate til kartet, og bildet av figuren. Uten bilde vises elementet. */
	FSlateBrush White;
	FSlateBrush Portrait;
	bool bPortrait = false;
};
