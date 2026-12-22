#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "FusionRules.h"
#include "UpgradeSim.h"
#include "../Weapons/WeaponSim.h"
#include "HordeUpgrades.generated.h"

class ABossCardManager;
class AHordeGameMode;
class AMenyActor;
class FRundeLogg;
enum class EHordeElement : uint8;
enum class EHordeKind : uint8;
struct FMenyKort;
enum class EKortvalg : uint8;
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

	/** Kortene, vaapenet og figuren samlet. */
	const FUpgradeFactors& GetFactors() const { return Factors; }
	/** Den passive effekten til vaapenet. Grunnangrepene teller her. */
	FWeaponSim& GetWeapon() { return Weapon; }
	int32 GetTaken(EHordeUpgrade Card) const { return Sim.GetTaken(Card); }
	int32 GetTotalTaken() const;
	const FCardSets& GetSets() const { return Sim.GetSets(); }
	/** Bossen er slaatt, og kortet hennes kommer ved neste nivaa. */
	void AddBossCard(EHordeKind Boss);
	/** Legger kortet i neste tilbud, til bilder. Id er noekkelen i SpecialRules. */
	void OfferSpecial(FName Id) { Sim.AddSpecial(SpecialRules::FindById(Id), true); }
	/** Spesialkortene spilleren har tatt, som plasser i SpecialRules::GetCards. */
	const TArray<int32>& GetSpecials() const { return Sim.GetSpecials(); }
	static FMenyKort MakeSpecialCard(int32 Card);
	/** Element nummer to i denne runden. false naar spilleren ikke har tatt noe. */
	bool GetSecondElement(EHordeElement& OutElement) const;
	/** De som kan bli nummer to for en med Own. */
	static TArray<EHordeElement> GetSecondChoices(EHordeElement Own);
	/** Her, og bare her, regnes vaapenet inn. */
	static FUpgradeFactors WithWeapon(FUpgradeFactors Cards, const FHordeWeaponStats& Stats);

	/** Deler ut Count tilfeldige powerups med en gang, med stjerner som i valgene, f.eks. fra en kiste. Svaret er kortene i rekkefoelge, klare til aa vises. */
	TArray<FMenyKort> GrantRandom(int32 Count, float FourStars = UpgradeRules::FourStars, float FiveStars = UpgradeRules::FiveStars);

	/** Navn, tekst og nivaa slik kortet skal vises. Level er nivaaet spilleren har fra foer, og Gain hvor mange kortet gir. */
	static FMenyKort MakeElementCard(EHordeElement Element);
	static FMenyKort MakeCard(EHordeUpgrade Card, EHordeElement Element, int32 Level, int32 Gain = 1);
	/** Det kortet gir til sammen paa dette nivaaet, f.eks. «+60%». Kort uten nivaaer gir en tom tekst. */
	static FString GetLevelText(EHordeUpgrade Card, int32 Level);
	static FMenyKort MakeFusionCard(const FFusionRecipe& InRecipe);
	/** Kortet paa tidslinja i resultatet, med samme tegn og stjerner som spilleren saa. Alle kort gaar gjennom her, en gang hver. */
	static void LogPick(FRundeLogg& Log, const FMenyKort& Card);
	/** Fusion-en spilleren har tatt i denne runden, eller null. */
	const FFusionRecipe* GetFusion() const { return Sim.IsFused() ? Recipe : nullptr; }
	FFusionPath GetFusionPath() const;
	/** De spilleren kan velge mellom i denne runden. */
	const TArray<const FFusionRecipe*>& GetFusionChoices() const { return Recipes; }
	/** Bestemmer hvilken av dem kortet gir. Gjoer ingenting etter at den er tatt. */
	void ChooseFusion(int32 Choice);
	/** Legger fram kortene paa nytt, f.eks. etter et nytt valg av Fusion. */
	void RefreshOffer() { ShowOffer(); }
	/** Kortet Auto Pick tok sist. Tallet oeker for hvert. */
	const FMenyKort& GetAutoPicked() const;
	int32 GetAutoPicks() const { return AutoPicks; }

	UHordeUpgrades();

private:
	/** Kortet for et tilbud. Level er nivaaet spilleren har fra foer. */
	FMenyKort MakeOfferCard(const FUpgradeOffer& Offer, int32 Level) const;
	void Fuse();
	void OnChoice(EKortvalg Choice, int32 Index);
	void OnPicked(int32 Index);
	/** Tar kortet og lar det virke. true naar det naadde toppen. bByPlayer er false naar Auto Pick valgte. */
	bool Take(int32 Index, bool bByPlayer = true);
	/** Forteller statistikken hvilke kort som ligger framme. */
	void CountOffer();
	void ShowOffer();
	/** Tar kortene etter listen til spilleren, uten aa stoppe runden. */
	void PickForPlayer();
	/** Lar nivaaene virke. MendLevels er nivaaer paa Mend. */
	void Apply(int32 MendLevels);
	EHordeElement GetElement() const;
	/** Navnet statistikken har paa kortet. */
	FName GetKey(const FUpgradeOffer& Offer) const;
	void UpdateFactors();
	void SetSecond(int32 Choice);
	/** Legger spesialkortet i bunken, hvis spilleren har det med. */
	void AddSpecial(int32 Card, bool bNow = false);
	/** Kortet til reaksjonen mellom de to elementene spilleren har, hvis de har en. */
	void AddReactionCard();
	AHordeGameMode* GetGameMode() const;

	TWeakObjectPtr<AMenyActor> Menu;
	/** Finnes foerst naar spilleren har tatt et kort fra en boss. */
	TWeakObjectPtr<ABossCardManager> BossCards;
	FUpgradeSim Sim;
	FUpgradeFactors Factors;
	FWeaponSim Weapon;
	TArray<EHordeElement> SecondChoices;
	/** Da tilbudet ble vist, i ekte tid. */
	double OfferedAt = 0.0;
	/** Plassen i SecondChoices, eller INDEX_NONE. */
	int32 Second = INDEX_NONE;
	TArray<const FFusionRecipe*> Recipes;
	/** Den av Recipes som er valgt, eller null. */
	const FFusionRecipe* Recipe = nullptr;
	/** Valg som er tatt i runden. */
	int32 Round = 0;
	/** Aldri null. */
	TSharedPtr<FMenyKort> AutoPicked;
	int32 AutoPicks = 0;
};
