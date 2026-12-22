#include "../HordeGameMode.h"
#include "../Upgrades/HordeUpgrades.h"
#include "MenyActor.h"
#include "MenyMelding.h"

/** Bilder av spesialkortene til -MenyBilder. De er for sjeldne til aa komme med av seg selv. */
namespace
{
	bool ShowSpecial(AMenyActor& Menu, FName Id)
	{
		const AHordeGameMode* GameMode = AHordeGameMode::Get(&Menu);
		UHordeUpgrades* Upgrades = GameMode ? GameMode->GetUpgrades() : nullptr;
		const int32 Card = SpecialRules::FindById(Id);
		if (!Upgrades || Upgrades->GetSpecials().Contains(Card)) { return true; }
		if (Menu.GetMaxed().IsOn()) { Menu.Confirm(); return false; }
		if (Menu.GetFlow().GetSide() != EMenyside::Upgrade)
		{
			Upgrades->OfferSpecial(Id);
			Upgrades->AddLevels(1);
			return false;
		}
		const FString Name = UHordeUpgrades::MakeSpecialCard(Card).Name;
		if (Menu.GetOffer().ContainsByPredicate([&Name](const FMenyKort& Shown) { return Shown.Name == Name; })) { return true; }
		Menu.PickCard(0);
		return false;
	}

	FMenyBilde MakePhoto(const TCHAR* Id, const TCHAR* After, const TCHAR* Card)
	{
		return FMenyBilde{ .Id = Id, .After = After, .Wait = 1.5f, .Before = [Card = FName(Card)](AMenyActor& Menu) { return ShowSpecial(Menu, Card); } };
	}

	const TMeldt<FMenyBilde> SignaturePhoto(MakePhoto(TEXT("08_special_signature"), TEXT("08_run_later"), TEXT("SecondDawn")));
	const TMeldt<FMenyBilde> HelperPhoto(MakePhoto(TEXT("08_special_helper"), TEXT("08_special_signature"), TEXT("CurtainCall")));
	const TMeldt<FMenyBilde> BossPhoto(MakePhoto(TEXT("08_special_boss"), TEXT("08_special_helper"), TEXT("LastToll")));
	const TMeldt<FMenyBilde> ReactionPhoto(MakePhoto(TEXT("08_special_reaction"), TEXT("08_special_boss"), TEXT("DrySummer")));
	const TMeldt<FMenyBilde> SteamPhoto(MakePhoto(TEXT("08_special_steam"), TEXT("08_special_reaction"), TEXT("HotSpring")));
}
