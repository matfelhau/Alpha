#include "HordeUpgrades.h"

#include "../Awakening/AwakeningProgress.h"
#include "../Fiender/EnemyText.h"
#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../HordeRoster.h"
#include "../IldriPawn.h"
#include "../Meny/MenyActor.h"
#include "../Meny/MenyFigurer.h"
#include "../ReactionRules.h"
#include "../Records/CardList.h"
#include "../Stats/CharacterStats.h"
#include "BossCardManager.h"
#include "CardPlanStore.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogUpgrades, Log, All);

UHordeUpgrades::UHordeUpgrades() : AutoPicked(MakeShared<FMenyKort>()) {}

const FMenyKort& UHordeUpgrades::GetAutoPicked() const { return *AutoPicked; }

void UHordeUpgrades::SetMenu(AMenyActor* InMenu)
{
	Menu = InMenu;
	if (!InMenu) { return; }
	InMenu->OnCardPicked.AddUObject(this, &UHordeUpgrades::OnPicked);
	InMenu->OnCardChoice.AddUObject(this, &UHordeUpgrades::OnChoice);
	InMenu->OnMaxedDone.AddUObject(this, &UHordeUpgrades::ShowOffer);
}

AHordeGameMode* UHordeUpgrades::GetGameMode() const
{
	return GetTypedOuter<AHordeGameMode>();
}

void UHordeUpgrades::ResetForRun(TConstArrayView<EHordeUpgrade> Boons)
{
	Sim.Reset(FMath::Rand());
	OfferedAt = 0.0;
	for (const EHordeUpgrade Boon : Boons) { Sim.Grant(Boon); }
	const UHordeSelection* Selection = UHordeSelection::Get(this);
	const FHordeWeapon* Equipped = Selection ? Selection->GetWeapon(Selection->GetSelected().Id) : nullptr;
	Weapon.Reset(WeaponRules::GetEffect(Equipped ? Equipped->Id : FName()), Equipped && Selection->IsSignature(Selection->GetSelected().Id, Equipped->Id));
	Recipes = Equipped ? FusionRules::Find(Selection->GetSelected().Id, Equipped->Id) : TArray<const FFusionRecipe*>();
	Recipe = Recipes.Num() > 0 ? Recipes[0] : nullptr;
	if (Recipe)
	{
		Sim.SetFusion(Recipe->Needs);
		// -HordeFusion starter runden med kortet paa topp, saa Fusion kommer ved foerste nivaa.
		if (FParse::Param(FCommandLine::Get(), TEXT("HordeFusion"))) { Sim.Give(Recipe->Needs, UpgradeRules::MaxLevel); }
	}
	const AHordeGameMode* GameMode = GetGameMode();
	if (GameMode && GameMode->GetHorde()) { GameMode->GetHorde()->SetHitBonus(Weapon.GetHitBonus()); }
	if (GameMode && GameMode->IsRushChosen())
	{
		// Livet kommer ikke tilbake i Boss Rush, og det er ingenting aa plukke opp. Kortene ville vaert bortkastet.
		Sim.LeaveOut(EHordeUpgrade::Vitality);
		Sim.LeaveOut(EHordeUpgrade::Magnet);
	}
	if (Selection)
	{
		for (const int32 Card : SpecialRules::GetStarting(Selection->GetSelected().Id, Selection->GetHelpers())) { AddSpecial(Card); }
		const FName Character = Selection->GetSelected().Id;
		for (const FDeckCard& Card : FCardDeck::GetCards(Character))
		{
			if (Card.IsLeveled() && !UCardPlanStore::Get().GetDeck().IsIn(Character, Card)) { Sim.LeaveOut(Card.Card); }
		}
	}
	// -HordeKort=LastToll legger kortet i det foerste tilbudet, til bilder og proeving.
	FString Special;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeKort="), Special)) { Sim.AddSpecial(SpecialRules::FindById(FName(Special)), true); }
	if (BossCards.IsValid()) { BossCards->ResetForRun(); }
	if (GameMode && GameMode->GetHorde()) { GameMode->GetHorde()->SetAwakening(Selection ? AwakeningProgress::Get(this, Selection->GetSelected().Id) : FHordeAwakening()); }
	SecondChoices = GetSecondChoices(Selection ? Selection->GetElement(Selection->GetSelected().Id) : EHordeElement::Fire);
	Sim.SetElements(SecondChoices.Num());
	SetSecond(INDEX_NONE);
	// -HordeElement2=Bloom starter runden med element nummer to, til bilder og proeving.
	FString Wanted;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeElement2="), Wanted))
	{
		SetSecond(SecondChoices.IndexOfByPredicate([&Wanted](EHordeElement Element) { return MenyFigurer::GetElementName(Element) == Wanted; }));
		if (Second != INDEX_NONE) { Sim.SetElements(0); }
		AddReactionCard();
	}
	UpdateFactors();
}

void UHordeUpgrades::UpdateFactors()
{
	Factors = Sim.GetFactors();
	const UHordeSelection* Selection = UHordeSelection::Get(this);
	if (!Selection) { return; }
	// Vaapenet kan bare byttes mellom rundene, saa det holder aa lese det her.
	const FHordeCharacter& Character = Selection->GetSelected();
	Factors = CharacterStats::WithCharacter(WithWeapon(Factors, Selection->GetWeaponStats(Character.Id)), Character.Stats);
}

FUpgradeFactors UHordeUpgrades::WithWeapon(FUpgradeFactors Cards, const FHordeWeaponStats& Stats)
{
	Cards.Damage *= Stats.Damage;
	Cards.AttackSpeed *= Stats.AttackSpeed;
	Cards.Area *= Stats.Area;
	return Cards;
}

TArray<EHordeElement> UHordeUpgrades::GetSecondChoices(EHordeElement Own)
{
	// Water er med for Steam. De andre kan legges til her naar de er proevd i spillet.
	TArray<EHordeElement> Choices = { EHordeElement::Fire, EHordeElement::Sound, EHordeElement::Bloom, EHordeElement::Water };
	Choices.Remove(Own);
	return Choices;
}

bool UHordeUpgrades::GetSecondElement(EHordeElement& OutElement) const
{
	if (!SecondChoices.IsValidIndex(Second)) { return false; }
	OutElement = SecondChoices[Second];
	return true;
}

void UHordeUpgrades::SetSecond(int32 Choice)
{
	Second = Choice;
	EHordeElement Element = EHordeElement::Fire;
	const EHordeEffect Effect = GetSecondElement(Element) ? EffectFor(Element) : EHordeEffect::None;
	const AHordeGameMode* GameMode = GetGameMode();
	if (GameMode && GameMode->GetHorde()) { GameMode->GetHorde()->SetSecondEffect(Effect); }
}

void UHordeUpgrades::AddSpecial(int32 Card, bool bNow)
{
	const UHordeSelection* Selection = UHordeSelection::Get(this);
	if (Card == INDEX_NONE || (Selection && !UCardPlanStore::Get().GetDeck().IsIn(Selection->GetSelected().Id, { EHordeUpgrade::Count, Card }))) { return; }
	Sim.AddSpecial(Card, bNow);
}

void UHordeUpgrades::AddReactionCard()
{
	EHordeElement Element = EHordeElement::Fire;
	if (!GetSecondElement(Element)) { return; }
	const UHordeSelection* Selection = UHordeSelection::Get(this);
	const EHordeElement Own = Selection ? Selection->GetElement(Selection->GetSelected().Id) : EHordeElement::Fire;
	switch (ReactionRules::Find(EffectFor(Own), EffectFor(Element)))
	{
	case EHordeReaction::Wildfire: AddSpecial(SpecialRules::Find(ESpecialKind::Reaction, TEXT("Wildfire"))); break;
	case EHordeReaction::Steam: AddSpecial(SpecialRules::Find(ESpecialKind::Reaction, TEXT("Steam"))); break;
	default: break;
	}
}

void UHordeUpgrades::AddBossCard(EHordeKind Boss)
{
	const TCHAR* Owner = Boss == EHordeKind::Bellwether ? TEXT("Bellwether") : Boss == EHordeKind::MotherLantern ? TEXT("MotherLantern") : TEXT("");
	AddSpecial(SpecialRules::Find(ESpecialKind::Boss, Owner), true);
}

int32 UHordeUpgrades::GetTotalTaken() const
{
	int32 Sum = 0;
	for (int32 Index = 0; Index < static_cast<int32>(EHordeUpgrade::Count); ++Index) { Sum += Sim.GetTaken(static_cast<EHordeUpgrade>(Index)); }
	// Disse gir ingen nivaaer, men skal ogsaa vises med en gang.
	Sum += Sim.HasSecondElement() ? 1 : 0;
	Sum += Sim.IsFused() ? 1 : 0;
	Sum += Sim.GetSpecials().Num();
	return Sum;
}

void UHordeUpgrades::AddLevels(int32 Levels)
{
	const bool bShown = Sim.IsChoosing();
	Sim.AddLevels(Levels);
	if (!Menu.IsValid())
	{
		while (Sim.IsChoosing()) { Take(0); }
		return;
	}
	if (bShown) { return; }
	if (UCardPlanStore::Get().IsAutoPick() && !AMenyActor::IsPhotographing()) { PickForPlayer(); }
	else { ShowOffer(); }
}

void UHordeUpgrades::PickForPlayer()
{
	while (Sim.IsChoosing())
	{
		const int32 Index = UCardPlanStore::Get().GetPlan().Pick(Sim.GetOffer());
		const FUpgradeOffer& Offer = Sim.GetOffer()[Index];
		*AutoPicked = MakeOfferCard(Offer, Sim.GetTaken(Offer.Card));
		++AutoPicks;
		CountOffer();
		Take(Index, false);
	}
}

void UHordeUpgrades::OnChoice(EKortvalg Choice, int32 Index)
{
	const bool bDone = Choice == EKortvalg::Reroll ? Sim.Reroll() : Choice == EKortvalg::Banish ? Sim.Banish(Index) : Sim.Hold(Index);
	if (bDone) { ShowOffer(); }
}

void UHordeUpgrades::OnPicked(int32 Index)
{
	const EHordeUpgrade Card = Sim.GetOffer().IsValidIndex(Index) ? Sim.GetOffer()[Index].Card : EHordeUpgrade::Count;
	++Round;
	// Neste tilbud venter til oeyeblikket er over.
	if (Take(Index) && Menu.IsValid()) { Menu->ShowMaxed(MakeCard(Card, GetElement(), 0, UpgradeRules::MaxLevel)); }
	else { ShowOffer(); }
}

EHordeElement UHordeUpgrades::GetElement() const
{
	const AHordeGameMode* GameMode = GetGameMode();
	const AIldriPawn* Player = GameMode ? GameMode->GetIldri() : nullptr;
	return Player ? Player->GetElement() : EHordeElement::Fire;
}

FName UHordeUpgrades::GetKey(const FUpgradeOffer& Offer) const
{
	FCardId Id{ Offer.Card, GetElement() };
	if (Offer.IsElement())
	{
		Id.Type = ECardType::SecondElement;
		Id.Element = SecondChoices[Offer.Element];
	}
	else if (Offer.IsSpecial())
	{
		Id.Type = ECardType::Special;
		Id.Special = Offer.Special;
	}
	else if (Offer.bFusion && Recipe)
	{
		Id.Type = ECardType::Fusion;
		Id.Fusion = Recipe->Fusion;
	}
	return CardList::GetKey(Id);
}

void UHordeUpgrades::CountOffer()
{
	AHordeGameMode* GameMode = GetGameMode();
	if (!GameMode || !Sim.IsChoosing()) { return; }
	TArray<FName> Keys;
	for (const FUpgradeOffer& Offer : Sim.GetOffer()) { Keys.Add(GetKey(Offer)); }
	GameMode->GetCounter().AddOffer(Keys);
	// Reroll, Banish og Hold er en del av det samme valget.
	if (OfferedAt <= 0.0) { OfferedAt = FPlatformTime::Seconds(); }
}

void UHordeUpgrades::ShowOffer()
{
	if (!Menu.IsValid()) { return; }
	TArray<FMenyKort> Cards;
	for (const FUpgradeOffer& Offer : Sim.GetOffer())
	{
		Cards.Add(MakeOfferCard(Offer, Sim.GetTaken(Offer.Card)));
	}
	CountOffer();
	FMenyKortvalg Choices;
	Choices.Rerolls = Sim.GetRerolls();
	Choices.Banishes = Sim.GetBanishes();
	Choices.Holds = Sim.GetHolds();
	Choices.Round = Round;
	if (Sim.GetHeld() != EHordeUpgrade::Count) { Choices.Held = MakeCard(Sim.GetHeld(), GetElement(), 0).Name; }
	Menu->SetOffer(Cards, Choices);
}

FMenyKort UHordeUpgrades::MakeOfferCard(const FUpgradeOffer& Offer, int32 Level) const
{
	if (Offer.bFusion && Recipe) { return MakeFusionCard(*Recipe); }
	if (Offer.IsElement())
	{
		FMenyKort Card = MakeElementCard(SecondChoices[Offer.Element]);
		Card.Stars = Offer.Stars;
		return Card;
	}
	if (Offer.IsSpecial()) { return MakeSpecialCard(Offer.Special); }
	FMenyKort Card = MakeCard(Offer.Card, GetElement(), Level, Offer.GetLevels());
	Card.Stars = Offer.Stars;
	Card.bLeveled = FUpgradeSim::IsLeveled(Offer);
	Card.bFavourite = UCardPlanStore::Get().GetPlan().IsFavourite(Offer.Card);
	if (UHordeSelection* Selection = UHordeSelection::Get(this))
	{
		const FName Ability = UpgradeRules::GetGoodWith(Offer.Card, Selection->GetSelected().Abilities);
		if (!Ability.IsNone()) { Card.GoodWith = MenyFigurer::GetAbilityName(Selection, Ability); }
	}
	return Card;
}

FMenyKort UHordeUpgrades::MakeFusionCard(const FFusionRecipe& InRecipe)
{
	FMenyKort Card;
	Card.bFusion = true;
	Card.Icon = TEXT("Fusion");
	Card.Name = InRecipe.Name;
	Card.Text = InRecipe.Text;
	Card.MaxLevel = 1;
	Card.Stars = 5;
	return Card;
}

FMenyKort UHordeUpgrades::MakeSpecialCard(int32 Index)
{
	const FSpecialCard& Row = SpecialRules::GetCards()[Index];
	const FHordeCharacter* Character = UHordeRoster::Get().Find(Row.Owner);
	const FString Who = Character ? Character->Name : FString();
	const FString Ability = Row.Ability ? FName::NameToDisplayString(Row.Ability, false) : FString();
	FMenyKort Card;
	Card.bSpecial = true;
	Card.Icon = Row.Ability ? FName(Row.Ability) : FName(Row.Id);
	Card.Name = Row.Name;
	Card.MaxLevel = 1;
	Card.Stars = SpecialRules::Stars;
	switch (Row.Kind)
	{
	case ESpecialKind::Signature:
		Card.Portrait = Row.Owner;
		Card.Tag = GameText::CardOnlyFor(*Who);
		break;
	case ESpecialKind::Helper:
		Card.Portrait = Row.Owner;
		Card.Tag = GameText::HelperCard;
		break;
	case ESpecialKind::Boss:
	{
		const bool bBell = Row.Effect == ESpecialEffect::Toll;
		Card.Icon = bBell ? TEXT("Bell") : TEXT("Lantern");
		Card.Tag = GameText::CardFrom(EnemyText::GetName(bBell ? EHordeKind::Bellwether : EHordeKind::MotherLantern));
		break;
	}
	case ESpecialKind::Reaction:
		Card.Icon = TEXT("Reaction");
		Card.Pair = { EHordeElement::Fire, Row.Effect == ESpecialEffect::WiderSteam ? EHordeElement::Water : EHordeElement::Bloom };
		Card.Tag = GameText::ReactionCard;
		break;
	}
	switch (Row.Effect)
	{
	case ESpecialEffect::Twice: Card.Text = GameText::TwiceText(*Ability); break;
	case ESpecialEffect::ExtraRing: Card.Text = GameText::ExtraRingText(*Ability); break;
	case ESpecialEffect::Sooner: Card.Text = GameText::SoonerText(*Ability, FMath::RoundToInt32((1.f - SpecialRules::SoonerWait) * 100.f)); break;
	case ESpecialEffect::HelperSooner: Card.Text = GameText::HelperSoonerText(*Who, FMath::RoundToInt32((1.f - SpecialRules::HelperWait) * 100.f)); break;
	case ESpecialEffect::HelperTwice: Card.Text = GameText::HelperTwiceText(*Who, *Ability); break;
	case ESpecialEffect::Toll: Card.Text = GameText::TollText(FMath::RoundToInt32(SpecialRules::TollEvery)); break;
	case ESpecialEffect::LanternDust: Card.Text = GameText::LanternDustText; break;
	case ESpecialEffect::WiderSteam: Card.Text = GameText::HotSpringText(FMath::RoundToInt32((SpecialRules::SteamReach - 1.f) * 100.f)); break;
	case ESpecialEffect::WiderReaction: Card.Text = GameText::DrySummerText(FMath::RoundToInt32((SpecialRules::ReactionReach - 1.f) * 100.f)); break;
	}
	return Card;
}

void UHordeUpgrades::LogPick(FRundeLogg& Log, const FMenyKort& Card)
{
	Log.AddPick(Card.Icon, Card.Stars, Card.Icon == TEXT("Potency"));
}

FFusionPath UHordeUpgrades::GetFusionPath() const
{
	FFusionPath Path{ Recipe, Recipe ? Sim.GetTaken(Recipe->Needs) : 0, Sim.IsFused() };
	for (const FFusionRecipe* Entry : Recipes) { if (Entry != Recipe) { Path.Other = Entry; } }
	return Path;
}

void UHordeUpgrades::ChooseFusion(int32 Choice)
{
	if (Recipes.IsValidIndex(Choice) && !Sim.IsFused()) { Recipe = Recipes[Choice]; }
}

void UHordeUpgrades::Fuse()
{
	if (!Recipe) { return; }
	Weapon.SetFusion(Recipe->Fusion);
	UE_LOG(LogUpgrades, Display, TEXT("FUSION %s"), Recipe->Name);
}

bool UHordeUpgrades::Take(int32 Index, bool bByPlayer)
{
	FUpgradeOffer Taken;
	if (!Sim.Choose(Index, Taken)) { return false; }
	if (AHordeGameMode* GameMode = GetGameMode())
	{
		LogPick(GameMode->GetRunLog(), MakeOfferCard(Taken, 0));
		// Uten meny er ingenting tilbudt.
		if (Menu.IsValid()) { GameMode->GetCounter().AddPick(GetKey(Taken), bByPlayer ? Index : INDEX_NONE, Taken.Stars, FPlatformTime::Seconds() - OfferedAt); }
	}
	OfferedAt = 0.0;
	if (Taken.IsElement())
	{
		SetSecond(Taken.Element);
		AddReactionCard();
		UE_LOG(LogUpgrades, Display, TEXT("ELEMENT2 %s"), *MenyFigurer::GetElementName(SecondChoices[Taken.Element]));
		return false;
	}
	if (Taken.IsSpecial())
	{
		Apply(0);
		AHordeGameMode* GameMode = GetGameMode();
		if (GameMode && !BossCards.IsValid() && (Factors.bToll || Factors.bLanternDust)) { BossCards = GameMode->GetWorld()->SpawnActor<ABossCardManager>(); }
		UE_LOG(LogUpgrades, Display, TEXT("SPESIALKORT %s"), SpecialRules::GetCards()[Taken.Special].Id);
		return false;
	}
	if (Taken.bFusion) { Fuse(); }
	Apply(Taken.Card == EHordeUpgrade::Mend ? Taken.GetLevels() : 0);
	UE_LOG(LogUpgrades, Display, TEXT("POWERUP kort=%d stjerner=%d nivaa=%d venter=%d"), static_cast<int32>(Taken.Card), Taken.Stars, Sim.GetTaken(Taken.Card), Sim.GetWaiting());
	return FUpgradeSim::IsLeveled(Taken) && Sim.GetTaken(Taken.Card) >= FUpgradeSim::GetMaxLevel(Taken.Card);
}

TArray<FMenyKort> UHordeUpgrades::GrantRandom(int32 Count, float FourStars, float FiveStars)
{
	int32 Levels[static_cast<int32>(EHordeUpgrade::Count)];
	for (int32 Index = 0; Index < static_cast<int32>(EHordeUpgrade::Count); ++Index) { Levels[Index] = Sim.GetTaken(static_cast<EHordeUpgrade>(Index)); }
	TArray<FMenyKort> Cards;
	int32 MendLevels = 0;
	for (const FUpgradeOffer& Gift : Sim.GrantRandom(Count, FourStars, FiveStars))
	{
		int32& Level = Levels[static_cast<int32>(Gift.Card)];
		Cards.Add(MakeOfferCard(Gift, Level));
		if (Gift.bFusion) { Fuse(); }
		Level += Gift.GetLevels();
		MendLevels += Gift.Card == EHordeUpgrade::Mend ? Gift.GetLevels() : 0;
		if (AHordeGameMode* GameMode = GetGameMode())
		{
			LogPick(GameMode->GetRunLog(), Cards.Last());
			GameMode->GetCounter().AddGranted(GetKey(Gift), Gift.Stars);
		}
	}
	Apply(MendLevels);
	UE_LOG(LogUpgrades, Display, TEXT("POWERUP utdelt=%d"), Cards.Num());
	return Cards;
}

void UHordeUpgrades::Apply(int32 MendLevels)
{
	const AHordeGameMode* GameMode = GetGameMode();
	AIldriPawn* Player = GameMode ? GameMode->GetIldri() : nullptr;
	const float HealthBefore = Player ? Player->GetMaxHealth() : 0.f;
	UpdateFactors();
	if (GameMode && GameMode->GetHorde()) { GameMode->GetHorde()->SetEffectStrength(Factors.EffectStrength); }
	if (Player) { Player->Heal(Player->GetMaxHealth() - HealthBefore + Player->GetMaxHealth() * UpgradeRules::Mend * MendLevels); }
}

FString UHordeUpgrades::GetLevelText(EHordeUpgrade Card, int32 Level)
{
	return FUpgradeSim::GetMaxLevel(Card) > 0 ? GameText::Gives(UpgradeRules::GetPercent(Card, Level)) : FString();
}

FMenyKort UHordeUpgrades::MakeElementCard(EHordeElement Element)
{
	FMenyKort Card;
	const FString Name = MenyFigurer::GetElementName(Element);
	Card.Icon = FName(Name);
	Card.Name = Name;
	Card.Text = GameText::SecondElementText(MenyFigurer::GetEffectName(Element));
	Card.MaxLevel = 1;
	Card.Element = Element;
	return Card;
}

FMenyKort UHordeUpgrades::MakeCard(EHordeUpgrade Card, EHordeElement Element, int32 Level, int32 Gain)
{
	FMenyKort Result;
	Result.Level = Level;
	Result.MaxLevel = FUpgradeSim::GetMaxLevel(Card);
	Result.Gain = Gain;
	for (int32 Number = 1; Number <= Result.MaxLevel; ++Number) { Result.LevelTexts.Add(GetLevelText(Card, Number)); }
	if (Card == EHordeUpgrade::Potency) { Result.Element = Element; }
	auto Fill = [&Result, Card, Gain](const TCHAR* Icon, const TCHAR* Name, FString (*Text)(int32))
	{
		Result.Icon = Icon;
		Result.Name = Name;
		Result.Text = Text(UpgradeRules::GetPercent(Card, Gain));
	};
	switch (Card)
	{
	case EHordeUpgrade::Power: Fill(TEXT("Power"), GameText::Power, &GameText::PowerText); break;
	case EHordeUpgrade::Tempo: Fill(TEXT("Tempo"), GameText::Tempo, &GameText::TempoText); break;
	case EHordeUpgrade::Reach: Fill(TEXT("Reach"), GameText::Reach, &GameText::ReachText); break;
	case EHordeUpgrade::Swift: Fill(TEXT("Swift"), GameText::Swift, &GameText::SwiftText); break;
	case EHordeUpgrade::Magnet: Fill(TEXT("Magnet"), GameText::Magnet, &GameText::MagnetText); break;
	case EHordeUpgrade::Vitality: Fill(TEXT("Vitality"), GameText::Vitality, &GameText::VitalityText); break;
	case EHordeUpgrade::Potency:
		switch (Element)
		{
		case EHordeElement::Sound: Fill(TEXT("Potency"), GameText::PotencySound, &GameText::PotencySoundText); break;
		case EHordeElement::Bloom: Fill(TEXT("Potency"), GameText::PotencyBloom, &GameText::PotencyBloomText); break;
		case EHordeElement::Water: Fill(TEXT("Potency"), GameText::PotencyWater, &GameText::PotencyWaterText); break;
		case EHordeElement::Time: Fill(TEXT("Potency"), GameText::PotencyTime, &GameText::PotencyTimeText); break;
		case EHordeElement::Gravity: Fill(TEXT("Potency"), GameText::PotencyGravity, &GameText::PotencyGravityText); break;
		case EHordeElement::Magnetism: Fill(TEXT("Potency"), GameText::PotencyMagnetism, &GameText::PotencyMagnetismText); break;
		case EHordeElement::Ink: Fill(TEXT("Potency"), GameText::PotencyInk, &GameText::PotencyInkText); break;
		default: Fill(TEXT("Potency"), GameText::PotencyFire, &GameText::PotencyFireText); break;
		}
		break;
	default: Fill(TEXT("Mend"), GameText::Mend, &GameText::MendText); break;
	}
	return Result;
}
