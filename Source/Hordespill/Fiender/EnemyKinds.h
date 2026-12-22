#pragma once

#include "CoreMinimal.h"
#include "../HordespillTypes.h"

/** Alle fiendene. Bossene staar sist. Navnene spilleren ser, ligger i GameText.h. */
enum class EHordeKind : uint8
{
	/** Den vanlige i horden. */
	Gloamling,
	Skitter,
	Thornback,
	Lancer,
	Lampwisp,
	Bellwether,
	MotherLantern,
	Count
};

struct FHordeKindStats
{
	float Radius;
	/** Naar den gaar rett mot spilleren. */
	float Speed;
	float Health;
	float TouchDamage;
	/** 0 kan ikke dyttes, 1 som en vanlig fiende. */
	float KnockScale;
	/** Hvor lenge roettene holder, 1 som en vanlig fiende. */
	float RootScale;
	int32 Exp;
	/** Flest levende samtidig. */
	int32 MaxAlive;
	/** Tegneplasser, med rom for dem som holder paa aa doe. Fast blokk per type, se FHordeSim::FirstSlot. */
	int32 Slots;
};

namespace EnemyKinds
{
	inline constexpr int32 Num = static_cast<int32>(EHordeKind::Count);

	inline constexpr FHordeKindStats Stats[Num] = {
		// Radius, fart, liv, skade, dytt, roetter, EXP, levende, plasser
		{ Hordespill::EnemyRadius, Hordespill::EnemySpeed, Hordespill::EnemyHealth, Hordespill::EnemyTouchDamage, 1.f, 1.f, 1, Hordespill::MaxEnemies, Hordespill::MaxEnemies + 256 },
		{ 28.f, 430.f, 8.f, 5.f, 1.3f, 1.f, 1, 300, 400 },
		{ 95.f, 165.f, 160.f, 18.f, 0.12f, 0.7f, 8, 24, 32 },
		{ 58.f, 250.f, 45.f, 10.f, 0.6f, 1.f, 3, 24, 40 },
		{ Hordespill::EnemyRadius, 220.f, 26.f, 6.f, 1.f, 1.f, 3, 24, 40 },
		{ 190.f, 210.f, 1100.f, 25.f, 0.f, 0.35f, 60, 1, 2 },
		{ 170.f, 190.f, 1500.f, 20.f, 0.f, 0.35f, 90, 1, 2 },
	};

	inline constexpr const FHordeKindStats& Get(EHordeKind Kind) { return Stats[static_cast<int32>(Kind)]; }
	inline constexpr bool IsBoss(EHordeKind Kind) { return Kind == EHordeKind::Bellwether || Kind == EHordeKind::MotherLantern; }
	/** Den av bossene som ikke er Kind. */
	inline constexpr EHordeKind OtherBoss(EHordeKind Kind) { return Kind == EHordeKind::Bellwether ? EHordeKind::MotherLantern : EHordeKind::Bellwether; }
	/** De som faar egen livlinje. */
	inline constexpr bool IsTough(EHordeKind Kind) { return !IsBoss(Kind) && Get(Kind).Health >= 100.f; }
	/** For store til rutenettet i FHordeSim. De faa som finnes, sjekkes en og en. */
	inline constexpr bool IsLarge(EHordeKind Kind) { return Get(Kind).Radius > Hordespill::EnemyRadius; }

	inline constexpr int32 FirstSlot(EHordeKind Kind)
	{
		int32 First = 0;
		for (int32 Index = 0; Index < static_cast<int32>(Kind); ++Index) { First += Stats[Index].Slots; }
		return First;
	}
	inline constexpr int32 TotalSlots = FirstSlot(EHordeKind::Count);
}
