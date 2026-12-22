#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

/** Kortene man velger mellom ved nytt nivaa. Nye kort: legg til her, i UpgradeSim.cpp og i GameText.h. */
enum class EHordeUpgrade : uint8
{
	Power,
	Tempo,
	Reach,
	Swift,
	Magnet,
	Vitality,
	/** Styrker effekten til elementet spilleren har. Navn og tekst foelger elementet. */
	Potency,
	/** Fyller paa liv. Kommer bare naar det er for faa andre kort igjen, og kan alltid tas. */
	Mend,
	Count
};

/** Det alle nivaaene gir til sammen. Faktorer er 1 uten kort. */
struct FUpgradeFactors
{
	float Damage = 1.f;
	float AttackSpeed = 1.f;
	float Area = 1.f;
	float MoveSpeed = 1.f;
	float PickupRadius = 1.f;
	float MaxHealth = 1.f;
	float EffectStrength = 1.f;
};

/** Alle tallene for kortene. Oekningen legges til for hvert nivaa: tre Power gir 1 + 3 * 0,2. */
namespace UpgradeRules
{
	inline constexpr int32 CardsPerOffer = 3;
	inline constexpr int32 MaxLevel = 5;
	inline constexpr float Power = 0.20f;
	inline constexpr float Tempo = 0.12f;
	inline constexpr float Reach = 0.15f;
	inline constexpr float Swift = 0.08f;
	inline constexpr float Magnet = 0.30f;
	inline constexpr float Vitality = 0.20f;
	inline constexpr float Potency = 0.25f;
	/** Andel av fullt liv. */
	inline constexpr float Mend = 0.30f;
}

/** Nivaaene paa kortene og koeen av valg i en runde. Ren C++, saa den kan testes alene. */
class HORDESPILL_API FUpgradeSim
{
public:
	/** Eget froe per runde. Toemmer nivaaer, koe og tilbud. */
	void Reset(int32 Seed);
	/** Hele tallet fra FExpProgress::Add. Hvert nivaa gir ett valg. */
	void AddLevels(int32 Levels);
	/** Forkaster valgene som venter, men beholder nivaaene, f.eks. naar spilleren doer. */
	void DropChoices();

	/** Runden skal staa stille saa lenge dette er sant. */
	bool IsChoosing() const { return Offer.Num() > 0; }
	/** Ulike kort, hoeyst CardsPerOffer. */
	const TArray<EHordeUpgrade>& GetOffer() const { return Offer; }
	/** Valg som gjenstaar, medregnet det som vises. */
	int32 GetWaiting() const { return Waiting; }
	/** Tar kortet og legger fram neste tilbud. false hvis plassen er tom. */
	bool Choose(int32 Index, EHordeUpgrade& OutTaken);

	/** Et nivaa utenom valgene, f.eks. fra shoppen. false paa hoeyeste nivaa. */
	bool Grant(EHordeUpgrade Card);

	int32 GetTaken(EHordeUpgrade Card) const { return Taken[static_cast<int32>(Card)]; }
	/** 0 = uten tak. */
	static int32 GetMaxLevel(EHordeUpgrade Card) { return Card == EHordeUpgrade::Mend ? 0 : UpgradeRules::MaxLevel; }
	FUpgradeFactors GetFactors() const;

private:
	void DrawOffer();

	int32 Taken[static_cast<int32>(EHordeUpgrade::Count)] = {};
	TArray<EHordeUpgrade> Offer;
	FRandomStream Random;
	int32 Waiting = 0;
};
