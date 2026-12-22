#pragma once

#include "CoreMinimal.h"

struct FRecordBook;
struct FStatBook;

enum class EStatDel : uint8
{
	/** Navn og verdi over en strek. */
	Bars,
	/** En stolpe per runde, eldst til venstre. */
	Columns,
	/** Navn og verdi paa hver sin side. */
	Facts,
	/** Ukedagene nedover og timene bortover. */
	Week,
};

struct FStatRad
{
	FString Name;
	FString Value;
	/** Lengden paa streken, 0..1. */
	float Share = 0.f;
	FLinearColor Tint = FLinearColor::White;
};

/** En del av en gruppe, med egen overskrift. */
struct FStatDel
{
	EStatDel Kind = EStatDel::Facts;
	FString Title;
	TArray<FStatRad> Rows;
	/** Verdiene til Columns og Week. */
	TArray<float> Values;
	/** Teksten over den hoeyeste stolpen. */
	FString Top;

	bool IsEmpty() const { return Rows.Num() == 0 && Values.Num() == 0; }
};

struct FStatGruppe
{
	FString Name;
	/** Verdi og navn, hoeyst fire. */
	TArray<TPair<FString, FString>> Numbers;
	TArray<FStatDel> Left;
	TArray<FStatDel> Right;
};

/** Alt siden Statistics viser. Leses en gang, naar siden aapnes. Tall som ikke har skjedd, er ikke med. */
struct HORDESPILL_API FStatVisning
{
	static constexpr int32 NumGroups = 6;
	static constexpr int32 MaxBars = 5;
	/** Rundene i grafene. */
	static constexpr int32 MaxColumns = 20;

	TArray<FStatGruppe> Groups;
	/** Dagen tellingen begynte. */
	FString Since;
	bool bEmpty = true;

	static FStatVisning Read(const FStatBook& Stats, const FRecordBook& Records);
};

namespace Statistikktekst
{
	/** 3,184,220 eller 12.4 M. */
	HORDESPILL_API FString Number(double Value);
	/** 340 m eller 12.4 km. */
	HORDESPILL_API FString Way(double Meters);
	/** 0:41, 14:08 eller 2 h 5 m. */
	HORDESPILL_API FString Length(double Seconds);
	/** «Friday 20:00», med timen det er spilt mest. Tom uten tall. */
	HORDESPILL_API FString GetBusiestHour(const TArray<float>& Hours);
}
