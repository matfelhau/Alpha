#pragma once

#include "CoreMinimal.h"

enum class EHordeEffect : uint8;

/** Det som skjer naar to effekter ligger paa samme fiende. Tegning og virkning ligger hos den enkelte reaksjonen. */
enum class EHordeReaction : uint8
{
	None,
	/** Hagen tar fyr. Se WildfireSim.h. */
	Wildfire,
	/** Vannet koker, og en dampsky skader dem rundt. Se SteamSim.h. */
	Steam,
	Count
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

/**
 * Hvor sterke reaksjonene er denne runden. 1 er vanlig. Det eneste stedet kort og annet kan styrke dem.
 * Kommer i tillegg til FHordeSim::GetEffectStrength.
 */
class FReactionStrength
{
public:
	FReactionStrength() { Reset(); }
	void Reset() { for (float& Value : Values) { Value = 1.f; } }
	void Set(EHordeReaction Reaction, float Strength) { Values[static_cast<int32>(Reaction)] = FMath::Max(0.f, Strength); }
	float Get(EHordeReaction Reaction) const { return Values[static_cast<int32>(Reaction)]; }

private:
	float Values[static_cast<int32>(EHordeReaction::Count)];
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
