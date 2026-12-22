#pragma once

#include "CoreMinimal.h"

enum class EHordeEffect : uint8;

/** Det som skjer naar to effekter ligger paa samme fiende. Tegning og virkning ligger hos den enkelte reaksjonen. */
enum class EHordeReaction : uint8
{
	None,
	/** Hagen tar fyr. Se WildfireSim.h. */
	Wildfire,
};

struct FReactionRow
{
	EHordeEffect First;
	EHordeEffect Second;
	EHordeReaction Reaction;
};

struct FHordeReactionEvent
{
	EHordeReaction Reaction = EHordeReaction::None;
	FVector2f Position = FVector2f(0.f, 0.f);
};

/** Alle reaksjonene staar i tabellen i ReactionRules.cpp. En ny reaksjon er en ny linje der, og en test. */
namespace ReactionRules
{
	/** Sekunder foer samme fiende kan reagere igjen. */
	inline constexpr float Guard = 1.f;

	TConstArrayView<FReactionRow> GetTable();
	/** Rekkefoelgen har ikke noe aa si. None naar de to ikke reagerer. */
	EHordeReaction Find(EHordeEffect A, EHordeEffect B);
}
