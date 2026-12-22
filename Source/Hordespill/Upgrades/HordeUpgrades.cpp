#include "HordeUpgrades.h"

#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../HordeRoster.h"
#include "../IldriPawn.h"
#include "../Meny/MenyActor.h"

DEFINE_LOG_CATEGORY_STATIC(LogUpgrades, Log, All);

void UHordeUpgrades::SetMenu(AMenyActor* InMenu)
{
	Menu = InMenu;
	if (InMenu) { InMenu->OnCardPicked.AddUObject(this, &UHordeUpgrades::OnPicked); }
}

AHordeGameMode* UHordeUpgrades::GetGameMode() const
{
	return GetTypedOuter<AHordeGameMode>();
}

void UHordeUpgrades::ResetForRun(TConstArrayView<EHordeUpgrade> Boons)
{
	Sim.Reset(FMath::Rand());
	for (const EHordeUpgrade Boon : Boons) { Sim.Grant(Boon); }
	UpdateFactors();
}

void UHordeUpgrades::UpdateFactors()
{
	Factors = Sim.GetFactors();
	const UHordeSelection* Selection = UHordeSelection::Get(this);
	if (!Selection) { return; }
	// Vaapenet kan bare byttes mellom rundene, saa det holder aa lese det her.
	const FHordeWeaponStats Weapon = Selection->GetWeaponStats(Selection->GetSelected().Id);
	Factors.Damage *= Weapon.Damage;
	Factors.AttackSpeed *= Weapon.AttackSpeed;
	Factors.Area *= Weapon.Area;
}

int32 UHordeUpgrades::GetTotalTaken() const
{
	int32 Sum = 0;
	for (int32 Index = 0; Index < static_cast<int32>(EHordeUpgrade::Count); ++Index) { Sum += Sim.GetTaken(static_cast<EHordeUpgrade>(Index)); }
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
	if (!bShown) { ShowOffer(); }
}

void UHordeUpgrades::OnPicked(int32 Index)
{
	Take(Index);
	ShowOffer();
}

void UHordeUpgrades::ShowOffer()
{
	if (!Menu.IsValid()) { return; }
	const AHordeGameMode* GameMode = GetGameMode();
	const AIldriPawn* Player = GameMode ? GameMode->GetIldri() : nullptr;
	const EHordeElement Element = Player ? Player->GetElement() : EHordeElement::Fire;
	TArray<FMenyKort> Cards;
	for (const EHordeUpgrade Card : Sim.GetOffer()) { Cards.Add(MakeCard(Card, Element, Sim.GetTaken(Card))); }
	Menu->SetOffer(Cards);
}

void UHordeUpgrades::Take(int32 Index)
{
	EHordeUpgrade Card;
	if (!Sim.Choose(Index, Card)) { return; }
	const AHordeGameMode* GameMode = GetGameMode();
	AIldriPawn* Player = GameMode ? GameMode->GetIldri() : nullptr;
	const float HealthBefore = Player ? Player->GetMaxHealth() : 0.f;
	UpdateFactors();
	if (GameMode && GameMode->GetHorde()) { GameMode->GetHorde()->SetEffectStrength(Factors.EffectStrength); }
	if (Player)
	{
		Player->Heal(Player->GetMaxHealth() - HealthBefore);
		if (Card == EHordeUpgrade::Mend) { Player->Heal(Player->GetMaxHealth() * UpgradeRules::Mend); }
	}
	UE_LOG(LogUpgrades, Display, TEXT("POWERUP kort=%d nivaa=%d venter=%d"), static_cast<int32>(Card), Sim.GetTaken(Card), Sim.GetWaiting());
}

FMenyKort UHordeUpgrades::MakeCard(EHordeUpgrade Card, EHordeElement Element, int32 Level)
{
	FMenyKort Result;
	Result.Level = Level;
	Result.MaxLevel = FUpgradeSim::GetMaxLevel(Card);
	auto Fill = [&Result](const TCHAR* Icon, const TCHAR* Name, FString (*Text)(int32), float PerLevel)
	{
		Result.Icon = Icon;
		Result.Name = Name;
		Result.Text = Text(FMath::RoundToInt32(PerLevel * 100.f));
	};
	switch (Card)
	{
	case EHordeUpgrade::Power: Fill(TEXT("Power"), GameText::Power, &GameText::PowerText, UpgradeRules::Power); break;
	case EHordeUpgrade::Tempo: Fill(TEXT("Tempo"), GameText::Tempo, &GameText::TempoText, UpgradeRules::Tempo); break;
	case EHordeUpgrade::Reach: Fill(TEXT("Reach"), GameText::Reach, &GameText::ReachText, UpgradeRules::Reach); break;
	case EHordeUpgrade::Swift: Fill(TEXT("Swift"), GameText::Swift, &GameText::SwiftText, UpgradeRules::Swift); break;
	case EHordeUpgrade::Magnet: Fill(TEXT("Magnet"), GameText::Magnet, &GameText::MagnetText, UpgradeRules::Magnet); break;
	case EHordeUpgrade::Vitality: Fill(TEXT("Vitality"), GameText::Vitality, &GameText::VitalityText, UpgradeRules::Vitality); break;
	case EHordeUpgrade::Potency:
		switch (Element)
		{
		case EHordeElement::Sound: Fill(TEXT("Potency"), GameText::PotencySound, &GameText::PotencySoundText, UpgradeRules::Potency); break;
		case EHordeElement::Bloom: Fill(TEXT("Potency"), GameText::PotencyBloom, &GameText::PotencyBloomText, UpgradeRules::Potency); break;
		default: Fill(TEXT("Potency"), GameText::PotencyFire, &GameText::PotencyFireText, UpgradeRules::Potency); break;
		}
		break;
	default: Fill(TEXT("Mend"), GameText::Mend, &GameText::MendText, UpgradeRules::Mend); break;
	}
	return Result;
}
