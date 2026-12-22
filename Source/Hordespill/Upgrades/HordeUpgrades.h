#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "UpgradeSim.h"
#include "../Weapons/WeaponSim.h"
#include "HordeUpgrades.generated.h"

class AHordeGameMode;
class AMenyActor;
enum class EHordeElement : uint8;
struct FMenyKort;
struct FHordeWeaponStats;

/** Kobler kortene til runden: viser dem i menyen, og lar det spilleren velger, virke med en gang. */
UCLASS()
class HORDESPILL_API UHordeUpgrades : public UObject
{
	GENERATED_BODY()

public:
	/** Null i automatiske kjoeringer. Da velges kortene av seg selv, saa runden aldri stopper. */
	void SetMenu(AMenyActor* InMenu);
	/** Boons er kort runden starter med paa nivaa 1. */
	void ResetForRun(TConstArrayView<EHordeUpgrade> Boons = {});
	void AddLevels(int32 Levels);
	/** Valgene som venter, forsvinner. Resultatet skal vises i stedet. */
	void NotifyPlayerDied() { Sim.DropChoices(); }

	/** Kortene og vaapenet samlet. */
	const FUpgradeFactors& GetFactors() const { return Factors; }
	/** Den passive effekten til vaapenet. Grunnangrepene teller her. */
	FWeaponSim& GetWeapon() { return Weapon; }
	int32 GetTaken(EHordeUpgrade Card) const { return Sim.GetTaken(Card); }
	int32 GetTotalTaken() const;
	/** Her, og bare her, regnes vaapenet inn. */
	static FUpgradeFactors WithWeapon(FUpgradeFactors Cards, const FHordeWeaponStats& Stats);

	/** Deler ut Count tilfeldige powerups med en gang, med stjerner som i valgene, f.eks. fra en kiste. Svaret er kortene i rekkefoelge, klare til aa vises. */
	TArray<FMenyKort> GrantRandom(int32 Count);

	/** Navn, tekst og nivaa slik kortet skal vises. Level er nivaaet spilleren har fra foer, og Gain hvor mange kortet gir. */
	static FMenyKort MakeCard(EHordeUpgrade Card, EHordeElement Element, int32 Level, int32 Gain = 1);

private:
	void OnPicked(int32 Index);
	/** Tar kortet og lar det virke. */
	void Take(int32 Index);
	void ShowOffer();
	/** Lar nivaaene virke. MendLevels er nivaaer paa Mend. */
	void Apply(int32 MendLevels);
	EHordeElement GetElement() const;
	void UpdateFactors();
	AHordeGameMode* GetGameMode() const;

	TWeakObjectPtr<AMenyActor> Menu;
	FUpgradeSim Sim;
	FUpgradeFactors Factors;
	FWeaponSim Weapon;
};
