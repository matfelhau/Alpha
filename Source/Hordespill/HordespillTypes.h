#pragma once

#include "CoreMinimal.h"

/** Felles tall. Enheter er cm og sekunder. Bakken er Z = 0, arenaen er sentrert i origo. */
namespace Hordespill
{
	inline constexpr float ArenaHalfSize = 3000.f;

	inline constexpr float PlayerRadius = 40.f;
	inline constexpr float PlayerSpeed = 620.f;
	inline constexpr float PlayerMaxHealth = 100.f;

	inline constexpr float EnemyRadius = 42.f;
	inline constexpr float EnemySpeed = 270.f;
	inline constexpr float EnemyHealth = 20.f;
	inline constexpr float EnemyTouchDamage = 8.f;
	inline constexpr int32 MaxEnemies = 2000;

	inline constexpr float FireballDamage = 12.f;
	inline constexpr float FireballSpeed = 1700.f;
	inline constexpr float FireballRange = 1500.f;
	inline constexpr float FireballRadius = 34.f;

	/** Materialer (lages av Verktoy/lag_innhold.py). */
	// M_Toon: vektorparameter "Color", skalarparameter "Glow" (0 = vanlig, >0 = selvlysende).
	inline const TCHAR* const ToonMaterialPath = TEXT("/Game/Materialer/M_Toon.M_Toon");
	// M_ToonInstanced: per-instance custom data 0,1,2 = lineaer RGB, 3 = hvitt treffblink 0..1, 4 = glow.
	inline const TCHAR* const ToonInstancedMaterialPath = TEXT("/Game/Materialer/M_ToonInstanced.M_ToonInstanced");
	inline constexpr int32 ToonCustomDataFloats = 5;
	// PP_Toon: post process med celleskygge og konturer.
	inline const TCHAR* const ToonPostProcessPath = TEXT("/Game/Materialer/PP_Toon.PP_Toon");

	/** Fargene fra karakterarket, sRGB. Bruk FLinearColor(FColor) for lineaer verdi. */
	inline const FColor Red(0xCF, 0x31, 0x36);
	inline const FColor Orange(0xFF, 0x7A, 0x38);
	inline const FColor Yellow(0xFF, 0xC9, 0x5C);
	inline const FColor Cream(0xFF, 0xFA, 0xF2);
	inline const FColor Navy(0x2C, 0x20, 0x3E);
	inline const FColor Gold(0xEB, 0xAD, 0x4A);
	inline const FColor Skin(0xFF, 0xDC, 0xC4);
}
