#pragma once

#include "CoreMinimal.h"
#include "../Records/RecordBook.h"

/** En figur i listen paa Records. */
struct FRekordFigur
{
	/** Plassen i MenyFigurer::All. */
	int32 Figure = INDEX_NONE;
	FCharacterRecord Record;
};

/** En fiende slik Field Guide viser den. */
struct FRekordFiende
{
	EHordeKind Kind = EHordeKind::Gloamling;
	FString Name;
	FString Text;
	bool bMet = false;
	int32 Kills = 0;
	int32 Marks = 0;
	/** Drapene som gir neste merke. 0 naar alle er tatt. */
	int32 NextMark = 0;
	/** Navn og verdi, ovenfra. */
	TArray<TPair<FString, FString>> Facts;
};

/** Alt de to sidene viser. Leses en gang, naar siden aapnes. */
struct HORDESPILL_API FRekordVisning
{
	FBestRun Longest;
	int32 Runs = 0;
	int32 Kills = 0;
	int32 Bosses = 0;
	double Seconds = 0.0;
	/** Flest runder foerst. Figurer uten runder, og ukjente, er ikke med. */
	TArray<FRekordFigur> Figures;
	/** Alle fiendene, i rekkefoelgen til EHordeKind. */
	TArray<FRekordFiende> Enemies;

	static FRekordVisning Read(const FRecordBook& Book);
};

namespace Rekordtekst
{
	/** Det skjulte navnet kommer foerst naar fienden er moett. */
	HORDESPILL_API FString GetName(EHordeKind Kind);
	HORDESPILL_API FString Played(double Seconds);
	/** Dec 22. Med aar naar det ikke er i aar. */
	HORDESPILL_API FString Date(const FDateTime& When, int32 ThisYear);
	/** Navnet paa figuren, eller tomt naar den ikke finnes lenger. */
	HORDESPILL_API FString GetCharacter(FName Id);
}
