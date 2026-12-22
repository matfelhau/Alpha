#pragma once

#include "CoreMinimal.h"
#include "../HordeRoster.h"
#include "../Upgrades/FusionRules.h"
#include "../Upgrades/SpecialCards.h"
#include "../Upgrades/UpgradeSim.h"

enum class ECardType : uint8
{
	/** Gaar opp i nivaa. */
	Level,
	/** Element nummer to i runden. */
	SecondElement,
	Fusion,
	/** Fra en figur, en hjelper, en boss eller en reaksjon. */
	Special
};

/** Et kort slik samlingen kjenner det. Kortet som foelger elementet, er ett kort per element. */
struct FCardId
{
	EHordeUpgrade Card = EHordeUpgrade::Power;
	EHordeElement Element = EHordeElement::Fire;
	ECardType Type = ECardType::Level;
	EHordeFusion Fusion = EHordeFusion::None;
	/** Plassen i SpecialRules::GetCards. */
	int32 Special = INDEX_NONE;

	/** Faar fargen til elementet. */
	bool HasElement() const { return Type == ECardType::SecondElement || (Type == ECardType::Level && Card == EHordeUpgrade::Potency); }
};

/** Alle kortene i spillet, i rekkefoelgen samlingen viser dem. Nye kort og elementer legges til i CardList.cpp. */
namespace CardList
{
	HORDESPILL_API const TArray<FCardId>& All();
	/** Navnet kortet er lagret under. Kan ikke byttes. */
	HORDESPILL_API FName GetKey(const FCardId& Id);
	HORDESPILL_API FName GetKey(EHordeUpgrade Card, EHordeElement Element);
}
