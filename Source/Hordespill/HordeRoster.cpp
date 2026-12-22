#include "HordeRoster.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HordeGameMode.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"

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

bool UHordeRoster::HasModel(const FHordeCharacter& Character)
{
	return Exists(Character.Model);
}

bool UHordeRoster::HasWeaponModel(const FHordeCharacter& Character)
{
	return Exists(Character.Weapon.Model);
}

bool UHordeRoster::IsPlayable(const FHordeCharacter& Character)
{
	return Character.bReady && (Character.bStandIn || HasModel(Character));
}

UHordeSelection* UHordeSelection::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return UGameInstance::GetSubsystem<UHordeSelection>(World ? World->GetGameInstance() : nullptr);
}

const FHordeCharacter& UHordeSelection::GetSelected() const
{
	const UHordeRoster& Roster = UHordeRoster::Get();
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
	const FHordeCharacter* Character = UHordeRoster::Get().Find(Id);
	if (!Character || !UHordeRoster::IsPlayable(*Character)) { return false; }
	if (SelectedId != Id)
	{
		SelectedId = Id;
		OnSelectionChanged.Broadcast(*Character);
	}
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
