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
		// Ink kommer hit naar en figur kan bruke det. Et kort ingen kan faa, ville gjort samlingen umulig aa fylle.
		{ EHordeUpgrade::Mend },
		// De samme som UHordeUpgrades::GetSecondChoices.
		{ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::SecondElement },
		{ EHordeUpgrade::Count, EHordeElement::Sound, ECardType::SecondElement },
		{ EHordeUpgrade::Count, EHordeElement::Bloom, ECardType::SecondElement },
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

int32 CardList::GetPercent(EHordeUpgrade Card, int32 Level)
{
	float PerLevel = 0.f;
	switch (Card)
	{
	case EHordeUpgrade::Power: PerLevel = UpgradeRules::Power; break;
	case EHordeUpgrade::Tempo: PerLevel = UpgradeRules::Tempo; break;
	case EHordeUpgrade::Reach: PerLevel = UpgradeRules::Reach; break;
	case EHordeUpgrade::Swift: PerLevel = UpgradeRules::Swift; break;
	case EHordeUpgrade::Magnet: PerLevel = UpgradeRules::Magnet; break;
	case EHordeUpgrade::Vitality: PerLevel = UpgradeRules::Vitality; break;
	case EHordeUpgrade::Potency: PerLevel = UpgradeRules::Potency; break;
	case EHordeUpgrade::Mend: PerLevel = UpgradeRules::Mend; break;
	default: break;
	}
	return FMath::RoundToInt32(100.f * PerLevel * Level);
}
