#include "KortVisning.h"

#include "../GameText.h"
#include "../Records/CardList.h"
#include "../Upgrades/HordeUpgrades.h"
#include "MenyActor.h"
#include "MenyFigurer.h"
#include "RekordVisning.h"
#include "RundeVisning.h"

FMenyKort Korttekst::Make(const FCardId& Id)
{
	if (Id.Type == ECardType::SecondElement) { return UHordeUpgrades::MakeElementCard(Id.Element); }
	if (Id.Type == ECardType::Special) { return UHordeUpgrades::MakeSpecialCard(Id.Special); }
	if (Id.Type == ECardType::Fusion)
	{
		const FFusionRecipe* Recipe = FusionRules::GetRecipes().FindByPredicate([&Id](const FFusionRecipe& Entry) { return Entry.Fusion == Id.Fusion; });
		return Recipe ? UHordeUpgrades::MakeFusionCard(*Recipe) : FMenyKort();
	}
	return UHordeUpgrades::MakeCard(Id.Card, Id.Element, 0);
}

FKortsamling FKortsamling::Read(const FStatBook& Book)
{
	FKortsamling View;
	const int32 ThisYear = FDateTime::Now().GetYear();
	for (const FCardId& Id : CardList::All())
	{
		FSamlekort& Card = View.Cards.AddDefaulted_GetRef();
		Card.Key = CardList::GetKey(Id);
		Card.bElement = Id.HasElement();
		Card.Element = Id.Element;
		const FCardRecord& Record = Book.GetCard(Card.Key);
		Card.bFound = Record.IsFound();
		if (!Card.bFound)
		{
			Card.Name = GameText::Unknown;
			Card.Text = Id.Type == ECardType::Special ? FString(GameText::Stat::SpecialWhere) : Id.Type == ECardType::Fusion ? FString(GameText::Stat::FusionWhere) : Id.Type == ECardType::SecondElement ? FString(GameText::Stat::SecondWhere) : Card.bElement ? GameText::Stat::ShowsUpWith(MenyFigurer::GetElementName(Card.Element)) : FString(GameText::Stat::CardWhere);
			continue;
		}
		++View.Found;
		const FMenyKort Shown = Korttekst::Make(Id);
		Card.Icon = Shown.Icon;
		Card.Name = Shown.Name;
		Card.Text = Shown.Text;
		Card.Picked = Record.Picked;
		Card.Stars = Record.BestStars;
		if (Record.Offered > 0) { Card.Rate = FMath::Clamp(FMath::RoundToInt32(100.0 * Record.Picked / Record.Offered), 0, 100); }
		const bool bLevels = Id.Type == ECardType::Level && Shown.MaxLevel > 0;
		for (int32 Level = 1; bLevels && Level <= Shown.MaxLevel; ++Level) { Card.Effect.Add(UpgradeRules::GetPercent(Id.Card, Level)); }

		if (bLevels && Record.BestLevel > 0) { Card.Facts.Emplace(FString(GameText::Stat::HighestLevel), GameText::Stat::FoundOf(FMath::Min(Record.BestLevel, Shown.MaxLevel), Shown.MaxLevel)); }
		if (Record.BestStars > 0) { Card.Facts.Emplace(FString(GameText::Stat::BestStars), FString::FromInt(Record.BestStars)); }
		int32 Most = 0;
		FString Favorite;
		for (const TPair<FName, int32>& Used : Record.With)
		{
			const FString Character = Rekordtekst::GetCharacter(Used.Key);
			if (Used.Value > Most && !Character.IsEmpty())
			{
				Most = Used.Value;
				Favorite = Character;
			}
		}
		if (Most > 0) { Card.Facts.Emplace(FString(GameText::Stat::UsedMostWith), Favorite); }
		Card.Facts.Emplace(FString(GameText::Stat::LongestWith), RundeTekst::Countdown(FMath::FloorToInt32(Record.LongestRun)));
		Card.Facts.Emplace(FString(GameText::Stat::RunsWith), GameText::Stat::FoundOf(Record.Runs, FMath::Max(Record.Runs, Book.Runs)));
		if (Record.Granted > 0) { Card.Facts.Emplace(FString(GameText::Stat::FromChests), RundeTekst::Grouped(Record.Granted)); }
		if (Record.Found.GetTicks() > 0) { Card.Facts.Emplace(FString(GameText::Stat::FirstFound), Rekordtekst::Date(Record.Found, ThisYear)); }
	}
	return View;
}
