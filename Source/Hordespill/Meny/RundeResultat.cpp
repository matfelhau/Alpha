#include "RundeResultat.h"

#include "../BossManager.h"
#include "../Evner/TeamManager.h"
#include "../GameText.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../HordeRoster.h"
#include "../IldriPawn.h"
#include "../PickupManager.h"
#include "../Records/CardList.h"
#include "../Records/RecordBook.h"
#include "../Records/RunRank.h"
#include "../Records/StatBook.h"
#include "../Shop/HordeProgress.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Lag/RundeLagSystem.h"
#include "MenyActor.h"
#include "MenyFigurer.h"

TArray<FRundeAndel> RundeResultat::GetShares(const TArray<TPair<FString, double>>& Damage)
{
	struct FPart
	{
		FString Name;
		double Exact = 0.0;
		int32 Percent = 0;
	};
	double Sum = 0.0;
	for (const TPair<FString, double>& Entry : Damage) { Sum += FMath::Max(0.0, Entry.Value); }
	TArray<FRundeAndel> Shares;
	if (Sum <= 0.0) { return Shares; }

	TArray<FPart> Parts;
	int32 Missing = 100;
	for (const TPair<FString, double>& Entry : Damage)
	{
		if (Entry.Value <= 0.0) { continue; }
		FPart& Part = Parts.AddDefaulted_GetRef();
		Part.Name = Entry.Key;
		Part.Exact = 100.0 * Entry.Value / Sum;
		Part.Percent = FMath::FloorToInt32(Part.Exact);
		Missing -= Part.Percent;
	}
	// Prosentene som ble borte i avrundingen, gaar til dem som mistet mest.
	Parts.StableSort([](const FPart& A, const FPart& B) { return A.Exact - A.Percent > B.Exact - B.Percent; });
	for (int32 Index = 0; Index < Missing && Index < Parts.Num(); ++Index) { ++Parts[Index].Percent; }
	Parts.StableSort([](const FPart& A, const FPart& B) { return A.Exact > B.Exact; });
	for (const FPart& Part : Parts)
	{
		if (Part.Percent > 0) { Shares.Add({ Part.Name, Part.Percent, Part.Exact * Sum / 100.0 }); }
	}
	return Shares;
}

TArray<FString> RundeResultat::Group(const TArray<FString>& Names)
{
	TArray<FString> Grouped;
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		if (Names.Find(Names[Index]) != Index) { continue; }
		int32 Count = 0;
		for (const FString& Name : Names) { Count += Name == Names[Index] ? 1 : 0; }
		Grouped.Add(Count > 1 ? GameText::Times(Names[Index], Count) : Names[Index]);
	}
	return Grouped;
}

TArray<FRundePowerup> RundeResultat::GetPowerups(const UHordeUpgrades* Upgrades, EHordeElement Element)
{
	TArray<FRundePowerup> Powerups;
	for (int32 Index = 0; Upgrades && Index < static_cast<int32>(EHordeUpgrade::Count); ++Index)
	{
		const EHordeUpgrade Card = static_cast<EHordeUpgrade>(Index);
		const int32 Level = Upgrades->GetTaken(Card);
		// Mend virker med en gang og har ingen nivaaer.
		if (Level <= 0 || FUpgradeSim::GetMaxLevel(Card) == 0) { continue; }
		const FMenyKort Shown = UHordeUpgrades::MakeCard(Card, Element, Level);
		FRundePowerup& Powerup = Powerups.AddDefaulted_GetRef();
		Powerup.Icon = Shown.Icon;
		Powerup.Name = Shown.Name;
		Powerup.Level = Level;
		Powerup.bMaxed = Level >= FUpgradeSim::GetMaxLevel(Card);
		// Gull gaar foran fargen til elementet.
		Powerup.bElement = Card == EHordeUpgrade::Potency && !Powerup.bMaxed;
	}
	EHordeElement Second = EHordeElement::Fire;
	if (Upgrades && Upgrades->GetSecondElement(Second))
	{
		const FMenyKort Shown = UHordeUpgrades::MakeElementCard(Second);
		FRundePowerup& Powerup = Powerups.AddDefaulted_GetRef();
		Powerup.Icon = Shown.Icon;
		Powerup.Name = Shown.Name;
		Powerup.Level = 1;
	}
	if (const FFusionRecipe* Fusion = Upgrades ? Upgrades->GetFusion() : nullptr)
	{
		const FMenyKort Shown = UHordeUpgrades::MakeFusionCard(*Fusion);
		FRundePowerup& Powerup = Powerups.AddDefaulted_GetRef();
		Powerup.Icon = Shown.Icon;
		Powerup.Name = Shown.Name;
		Powerup.Level = 1;
	}
	return Powerups;
}

FRundeResultat RundeResultat::Read(const AHordeGameMode& GameMode)
{
	FRundeResultat Result;
	Result.Time = GameMode.GetRunTime();
	Result.bEndedEarly = GameMode.HasEndedEarly();
	const UHordeProgress* Progress = UHordeProgress::Get(&GameMode);
	if (Progress && !GameMode.GetTraining() && GameMode.IsEndless()) { Result.BestTime = Progress->GetBestBeforeRun(); }
	if (const URundeLagSystem* Lag = URundeLagSystem::Get(&GameMode)) { Result.BestStreak = Lag->GetBestStreak(); }
	if (const AIldriPawn* Player = GameMode.GetIldri()) 
	{
		Result.Element = Player->GetElement();
		if (!Result.bEndedEarly) { Result.Death = Player->GetHits().GetDeath(); }
	}
	if (const APickupManager* Pickups = GameMode.GetPickups()) { Result.Level = Pickups->GetProgress().GetLevel(); }
	Result.Powerups = GetPowerups(GameMode.GetUpgrades(), Result.Element);
	const UHordeUpgrades* Upgrades = GameMode.GetUpgrades();
	const UHordeSelection* Selection = UHordeSelection::Get(&GameMode);
	Result.Build = RundeBygg::GetRows(GameMode.GetFactors(), [Upgrades](EHordeUpgrade Card) { return Upgrades ? Upgrades->GetTaken(Card) : 0; }, Result.Element, Selection ? Selection->GetSelected().Stats : FHordeCharacterStats());
	// Navnet leses av de samme feltene som i historikken, saa det er likt begge steder.
	FPastRun Now;
	Now.Element = RecordRules::GetKey(Result.Element);
	for (int32 Index = 0; Upgrades && Index < static_cast<int32>(EHordeUpgrade::Count); ++Index)
	{
		const EHordeUpgrade Card = static_cast<EHordeUpgrade>(Index);
		if (Upgrades->GetTaken(Card) > 0) { Now.Cards.Add({ CardList::GetKey(Card, Result.Element), Upgrades->GetTaken(Card) }); }
	}
	if (const FFusionRecipe* Fusion = Upgrades ? Upgrades->GetFusion() : nullptr) { Now.Cards.Add({ CardList::GetKey(FCardId{ EHordeUpgrade::Count, EHordeElement::Fire, ECardType::Fusion, Fusion->Fusion }), 0 }); }
	Result.BuildName = RunRank::GetName(Now);
	Result.Log = GameMode.GetRunLog();
	const AHordeManager* Horde = GameMode.GetHorde();
	if (!Horde) { return Result; }
	Result.Kills = Horde->GetKillCount();
	if (const ABossManager* Bosses = Horde->GetBosses()) { Result.Bosses = Group(Bosses->GetDefeatedNames()); }

	const TArray<FMenyEvne> Abilities = MenyFigurer::GetAbilities(UHordeSelection::Get(&GameMode), MenyFigurer::GetSelected(&GameMode));
	TArray<TPair<FString, double>> Damage;
	// Skaden horden faar av bossen, er ikke spillerens og er ikke med.
	Damage.Emplace(Abilities.IsValidIndex(0) ? Abilities[0].Name : FString(GameText::Attack), Horde->GetDamageDone(EHordeDamage::Basic));
	Damage.Emplace(Abilities.IsValidIndex(1) ? Abilities[1].Name : FString(GameText::Attack), Horde->GetDamageDone(EHordeDamage::Trail));
	Damage.Emplace(Abilities.IsValidIndex(2) ? Abilities[2].Name : FString(GameText::Attack), Horde->GetDamageDone(EHordeDamage::Burst));
	if (const ATeamManager* Team = GameMode.GetTeam()) { Team->AddDamage(Damage); }
	EHordeElement Second = EHordeElement::Fire;
	const TCHAR* const Effect = MenyFigurer::GetEffectName(Result.Element);
	const bool bSecond = GameMode.GetUpgrades() && GameMode.GetUpgrades()->GetSecondElement(Second);
	Damage.Emplace(bSecond ? GameText::BothEffects(Effect, MenyFigurer::GetEffectName(Second)) : FString(Effect), Horde->GetDamageDone(EHordeDamage::Effect));
	Result.Damage = GetShares(Damage);
	return Result;
}
