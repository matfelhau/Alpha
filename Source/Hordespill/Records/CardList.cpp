#include "CardList.h"

#include "RecordBook.h"

const TArray<FCardId>& CardList::All()
{
	static const TArray<FCardId> List = []
	{
		TArray<FCardId> Cards = {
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
			{ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::Fusion, EHordeFusion::WildGarden },
			{ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::Fusion, EHordeFusion::Noon },
			{ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::Fusion, EHordeFusion::Solo },
			{ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::Fusion, EHordeFusion::HarvestMoon } };
		for (int32 Index = 0; Index < SpecialRules::GetCards().Num(); ++Index) { Cards.Add({ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::Special, EHordeFusion::None, Index }); }
		return Cards;
	}();
	return List;
}

FName CardList::GetKey(const FCardId& Id)
{
	if (Id.Type == ECardType::SecondElement) { return FName(*(TEXT("Element") + RecordRules::GetKey(Id.Element).ToString())); }
	if (Id.Type == ECardType::Special) { return FName(*(FString(TEXT("Special")) + SpecialRules::GetCards()[Id.Special].Id)); }
	if (Id.Type == ECardType::Level) { return GetKey(Id.Card, Id.Element); }
	switch (Id.Fusion)
	{
	case EHordeFusion::Daybreak: return TEXT("FusionDaybreak");
	case EHordeFusion::WallOfSound: return TEXT("FusionWallOfSound");
	case EHordeFusion::WildGarden: return TEXT("FusionWildGarden");
	case EHordeFusion::Noon: return TEXT("FusionNoon");
	case EHordeFusion::Solo: return TEXT("FusionSolo");
	case EHordeFusion::HarvestMoon: return TEXT("FusionHarvestMoon");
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
