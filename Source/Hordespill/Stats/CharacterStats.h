#pragma once

#include "CoreMinimal.h"
#include "../HordeRoster.h"

struct FRandomStream;
struct FUpgradeFactors;

/** Tallene paa Stats og Compare, i rekkefoelgen de vises. */
enum class EHordeStat : uint8 { Health, Attack, AttackSpeed, Reach, MoveSpeed, CritChance, CritDamage, Count };

/** Ett tall, delt i det figuren har selv og det vaapenet legger til. */
struct FHordeStatLine
{
	EHordeStat Stat = EHordeStat::Count;
	/** Liv, skade, slag i sekundet, meter, meter i sekundet eller andel. */
	float Base = 0.f;
	float Weapon = 0.f;
	float GetTotal() const { return Base + Weapon; }
};

/** Grunntallene til figurene, slik de er uten powerups. De samme tallene brukes i runden. */
namespace CharacterStats
{
	/** Regner figuren inn. Kortene og vaapenet staar fra foer. Her, og bare her. */
	HORDESPILL_API FUpgradeFactors WithCharacter(FUpgradeFactors Factors, const FHordeCharacterStats& Stats);
	/** Angrepstallene mangler naar figuren ikke har et grunnangrep ennaa. */
	HORDESPILL_API TArray<FHordeStatLine> Read(const FHordeCharacter& Character, EHordeElement Element, const FHordeWeaponStats& Weapon);
	HORDESPILL_API const FHordeStatLine* Find(const TArray<FHordeStatLine>& Lines, EHordeStat Stat);

	/** Faktoren et angrep skal ganges med: 1, eller CritDamage naar det er kritisk. Trekkes en gang per sveip, ring og puls, aldri per fiende. */
	HORDESPILL_API float RollCrit(FRandomStream& Random, const FUpgradeFactors& Factors);
}
