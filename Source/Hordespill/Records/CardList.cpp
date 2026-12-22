#include "CardList.h"

#include "RecordBook.h"

const TArray<FCardId>& CardList::All()
{
	static const TArray<FCardId> List = {
		{ EHordeUpgrade::Power },
		{ EHordeUpgrade::Tempo },
		{ EHordeUpgrade::Reach },
		{ EHordeUpgrade::Swift },
		{ EHordeUpgrade::Magnet },
		{ EHordeUpgrade::Vitality },
		{ EHordeUpgrade::Potency, EHordeElement::Fire },
		{ EHordeUpgrade::Potency, EHordeElement::Sound },
		{ EHordeUpgrade::Potency, EHordeElement::Bloom },
		{ EHordeUpgrade::Potency, EHordeElement::Water },
		{ EHordeUpgrade::Potency, EHordeElement::Time },
		{ EHordeUpgrade::Potency, EHordeElement::Gravity },
		{ EHordeUpgrade::Potency, EHordeElement::Magnetism },
		{ EHordeUpgrade::Potency, EHordeElement::Ink },
		{ EHordeUpgrade::Mend },
		// De samme som UHordeUpgrades::GetSecondChoices.
		{ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::SecondElement },
		{ EHordeUpgrade::Count, EHordeElement::Sound, ECardType::SecondElement },
		{ EHordeUpgrade::Count, EHordeElement::Bloom, ECardType::SecondElement },
		{ EHordeUpgrade::Count, EHordeElement::Water, ECardType::SecondElement },
		{ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::Fusion, EHordeFusion::Daybreak },
		{ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::Fusion, EHordeFusion::WallOfSound },
		{ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::Fusion, EHordeFusion::WildGarden } };
	return List;
}

FName CardList::GetKey(const FCardId& Id)
{
	if (Id.Type == ECardType::SecondElement) { return FName(*(TEXT("Element") + RecordRules::GetKey(Id.Element).ToString())); }
	if (Id.Type == ECardType::Level) { return GetKey(Id.Card, Id.Element); }
	switch (Id.Fusion)
	{
	case EHordeFusion::Daybreak: return TEXT("FusionDaybreak");
	case EHordeFusion::WallOfSound: return TEXT("FusionWallOfSound");
	case EHordeFusion::WildGarden: return TEXT("FusionWildGarden");
	default: return NAME_None;
	}
}

FName CardList::GetKey(EHordeUpgrade Card, EHordeElement Element)
{
	switch (Card)
	{
	case EHordeUpgrade::Power: return TEXT("Power");
	case EHordeUpgrade::Tempo: return TEXT("Tempo");
	case EHordeUpgrade::Reach: return TEXT("Reach");
	case EHordeUpgrade::Swift: return TEXT("Swift");
	case EHordeUpgrade::Magnet: return TEXT("Magnet");
	case EHordeUpgrade::Vitality: return TEXT("Vitality");
	case EHordeUpgrade::Potency: return FName(*(TEXT("Potency") + RecordRules::GetKey(Element).ToString()));
	case EHordeUpgrade::Mend: return TEXT("Mend");
	default: return NAME_None;
	}
}
