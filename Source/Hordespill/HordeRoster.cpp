#include "HordeRoster.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HordeGameMode.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Shop/HordeProgress.h"

namespace
{
	bool Exists(const FString& Path)
	{
		static const bool bHideModels = FParse::Param(FCommandLine::Get(), TEXT("HordeReserve"));
		return !bHideModels && !Path.IsEmpty() && FPackageName::DoesPackageExist(Path);
	}
}

const UHordeRoster& UHordeRoster::Get()
{
	return *GetDefault<UHordeRoster>();
}

const FHordeCharacter* UHordeRoster::Find(FName Id) const
{
	return Characters.FindByPredicate([Id](const FHordeCharacter& Character) { return Character.Id == Id; });
}

const FHordeWeapon* UHordeRoster::FindWeapon(FName Id) const
{
	return Id.IsNone() ? nullptr : Weapons.FindByPredicate([Id](const FHordeWeapon& Weapon) { return Weapon.Id == Id; });
}

TArray<FString> UHordeRoster::GetIdleActs(const FHordeCharacter& Character) const
{
	TArray<FString> Paths;
	const FHordeIdleActs* Acts = IdleActs.FindByPredicate([&Character](const FHordeIdleActs& Entry) { return Entry.Character == Character.Id; });
	if (!Acts || Character.Idle.IsEmpty()) { return Paths; }
	for (const FString& Clip : Acts->Clips) { Paths.Add(Character.Idle + Clip); }
	return Paths;
}

FString UHordeRoster::GetRevealPath(const FHordeCharacter& Character)
{
	FString Path = Character.Idle;
	return Path.RemoveFromEnd(TEXT("Idle")) ? Path + TEXT("Reveal") : FString();
}

bool UHordeRoster::HasModel(const FHordeCharacter& Character)
{
	return Exists(Character.Model);
}

bool UHordeRoster::HasWeaponModel(const FHordeWeapon& Weapon)
{
	return Exists(Weapon.Model);
}

bool UHordeRoster::IsPlayable(const FHordeCharacter& Character)
{
	return Character.bReady && (!Character.bUndecided || Character.bTrial) && (Character.bStandIn || HasModel(Character));
}

UHordeSelection* UHordeSelection::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return UGameInstance::GetSubsystem<UHordeSelection>(World ? World->GetGameInstance() : nullptr);
}

const FHordeCharacter& UHordeSelection::GetSelected() const
{
	const UHordeRoster& Roster = GetRoster();
	// -HordeFigur=lyric proever en figur som ikke er ferdig.
	FString Forced;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeFigur="), Forced))
	{
		if (const FHordeCharacter* Character = Roster.Find(FName(*Forced))) { return *Character; }
	}
	if (const FHordeCharacter* Character = Roster.Find(SelectedId)) { return *Character; }
	if (const FHordeCharacter* Character = Roster.GetCharacters().FindByPredicate(&UHordeRoster::IsPlayable)) { return *Character; }
	static const FHordeCharacter Nobody;
	return Roster.GetCharacters().Num() > 0 ? Roster.GetCharacters()[0] : Nobody;
}

bool UHordeSelection::SelectCharacter(FName Id)
{
	const FHordeCharacter* Character = GetRoster().Find(Id);
	if (!Character || !UHordeRoster::IsPlayable(*Character)) { return false; }
	if (SelectedId != Id)
	{
		SelectedId = Id;
		OnSelectionChanged.Broadcast(*Character);
		OnHelpersChanged.Broadcast();
	}
	return true;
}

const FHordeWeapon* UHordeSelection::GetWeapon(FName CharacterId) const
{
	const UHordeRoster& Roster = GetRoster();
	const FHordeCharacter* Character = Roster.Find(CharacterId);
	if (!Character) { return nullptr; }
	const FName* Chosen = Equipped.Find(CharacterId);
	const FHordeWeapon* Weapon = Chosen ? Roster.FindWeapon(*Chosen) : nullptr;
	return Weapon ? Weapon : Roster.FindWeapon(Character->DefaultWeapon);
}

TArray<const FHordeWeapon*> UHordeSelection::GetWeaponsFor(FName CharacterId) const
{
	TArray<const FHordeWeapon*> Usable;
	const UHordeRoster& Roster = GetRoster();
	if (const FHordeCharacter* Character = Roster.Find(CharacterId))
	{
		for (const FHordeWeapon& Weapon : Roster.GetWeapons())
		{
			if (!Roster.bWeaponsByType || Weapon.Hold == Character->WeaponType) { Usable.Add(&Weapon); }
		}
	}
	return Usable;
}

bool UHordeSelection::EquipWeapon(FName CharacterId, FName WeaponId)
{
	if (!GetRoster().Find(CharacterId)) { return false; }
	const bool bUsable = GetWeaponsFor(CharacterId).ContainsByPredicate([WeaponId](const FHordeWeapon* Weapon) { return Weapon->Id == WeaponId; });
	const FHordeWeapon* Before = GetWeapon(CharacterId);
	if (bUsable) { Equipped.Add(CharacterId, WeaponId); }
	else if (GetRoster().FindWeapon(WeaponId)) { return false; }
	else { Equipped.Remove(CharacterId); }
	const FHordeWeapon* Now = GetWeapon(CharacterId);
	if (Now != Before) { OnWeaponChanged.Broadcast(CharacterId, Now ? Now->Id : FName()); }
	return bUsable;
}

bool UHordeSelection::IsSignature(FName CharacterId, FName WeaponId) const
{
	const FHordeWeapon* Weapon = GetRoster().FindWeapon(WeaponId);
	return Weapon && !CharacterId.IsNone() && Weapon->SignatureOf == CharacterId;
}

FHordeWeaponStats UHordeSelection::GetWeaponStats(FName CharacterId, FName WeaponId) const
{
	const FHordeWeapon* Weapon = GetRoster().FindWeapon(WeaponId);
	if (!Weapon) { return FHordeWeaponStats(); }
	FHordeWeaponStats Stats = IsSignature(CharacterId, WeaponId) ? Weapon->Stats * Weapon->SignatureBonus : Weapon->Stats;
	const UHordeProgress* Progress = UGameInstance::GetSubsystem<UHordeProgress>(Cast<UGameInstance>(GetOuter()));
	if (Progress) { Stats.Damage *= FSummonBook::GetTemperDamage(Progress->GetSummons().GetTemper(WeaponId)); }
	return Stats;
}

FHordeWeaponStats UHordeSelection::GetWeaponStats(FName CharacterId) const
{
	const FHordeWeapon* Weapon = GetWeapon(CharacterId);
	return Weapon ? GetWeaponStats(CharacterId, Weapon->Id) : FHordeWeaponStats();
}

EHordeElement UHordeSelection::GetElement(FName CharacterId) const
{
	// -HordeElement=Sound velger element uten menyen.
	FString Forced;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeElement="), Forced))
	{
		const int64 Value = StaticEnum<EHordeElement>()->GetValueByNameString(Forced);
		if (Value != INDEX_NONE) { return static_cast<EHordeElement>(Value); }
	}
	if (const EHordeElement* Chosen = ChosenElements.Find(CharacterId)) { return *Chosen; }
	const FHordeCharacter* Character = GetRoster().Find(CharacterId);
	return Character ? Character->Element : EHordeElement::Fire;
}

TArray<EHordeElement> UHordeSelection::GetElementsFor(FName CharacterId) const
{
	const FHordeCharacter* Character = GetRoster().Find(CharacterId);
	if (!Character) { return {}; }
	TArray<EHordeElement> Usable = Character->Elements;
	if (!Usable.Contains(Character->Element)) { Usable.Insert(Character->Element, 0); }
	return Usable;
}

bool UHordeSelection::SetElement(FName CharacterId, EHordeElement Element)
{
	if (!GetElementsFor(CharacterId).Contains(Element)) { return false; }
	if (GetElement(CharacterId) != Element)
	{
		ChosenElements.Add(CharacterId, Element);
		OnElementChanged.Broadcast(CharacterId, Element);
	}
	return true;
}

TArray<FName> UHordeSelection::GetHelpers() const
{
	// -HordeLag=lyric,juniper velger laget uten menyen.
	FString Forced;
	if (FParse::Value(FCommandLine::Get(), TEXT("HordeLag="), Forced, false))
	{
		TArray<FString> Names;
		Forced.ParseIntoArray(Names, TEXT(","));
		FTeamPick Pick;
		for (const FString& Name : Names)
		{
			if (CanHelp(FName(*Name))) { Pick.Toggle(FName(*Name), GetSelected().Id); }
		}
		return Pick.GetHelpers(GetSelected().Id);
	}
	return Team.GetHelpers(GetSelected().Id);
}

bool UHordeSelection::CanHelp(FName Id) const
{
	const FHordeCharacter* Character = GetRoster().Find(Id);
	return Character && Id != GetSelected().Id && UHordeRoster::IsPlayable(*Character) && !TeamRules::GetAssist(Character->Abilities).IsNone();
}

bool UHordeSelection::ToggleHelper(FName Id)
{
	const bool bRemoving = Team.GetHelpers(GetSelected().Id).Contains(Id);
	if ((!bRemoving && !CanHelp(Id)) || !Team.Toggle(Id, GetSelected().Id)) { return false; }
	OnHelpersChanged.Broadcast();
	return true;
}

bool UHordeSelection::StartRun(FName Id)
{
	AHordeGameMode* GameMode = AHordeGameMode::Get(GetGameInstance());
	if (!GameMode || !SelectCharacter(Id)) { return false; }
	GameMode->RestartRun();
	return true;
}

bool UHordeSelection::HasAbility(const UObject* WorldContext, FName Ability)
{
	const UHordeSelection* Selection = Get(WorldContext);
	return Selection && Selection->GetSelected().Abilities.Contains(Ability);
}
