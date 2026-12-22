#include "WeaponSim.h"

#include "../GameText.h"

EWeaponEffect WeaponRules::GetEffect(FName Weapon)
{
	if (Weapon == TEXT("heartbreaker")) { return EWeaponEffect::WideFourth; }
	if (Weapon == TEXT("dawnless")) { return EWeaponEffect::FullCircleFifth; }
	if (Weapon == TEXT("wayside")) { return EWeaponEffect::SweepHeal; }
	if (Weapon == TEXT("first-light")) { return EWeaponEffect::FirstHit; }
	if (Weapon == TEXT("last-harvest")) { return EWeaponEffect::Execute; }
	if (Weapon == TEXT("garage-days")) { return EWeaponEffect::Push; }
	return EWeaponEffect::None;
}

FString WeaponRules::GetText(EWeaponEffect Effect)
{
	switch (Effect)
	{
	case EWeaponEffect::WideFourth: return GameText::WeaponWideFourth;
	case EWeaponEffect::FullCircleFifth: return GameText::WeaponFullCircleFifth;
	case EWeaponEffect::SweepHeal: return GameText::WeaponSweepHeal(SweepHealKills);
	case EWeaponEffect::FirstHit: return GameText::WeaponFirstHit;
	case EWeaponEffect::Execute: return GameText::WeaponExecute(FMath::RoundToInt32(ExecuteBelow * 100.f));
	case EWeaponEffect::Push: return GameText::WeaponPush;
	default: return FString();
	}
}

FString WeaponRules::GetSignatureText(EWeaponEffect Effect, const FString& Character)
{
	switch (Effect)
	{
	case EWeaponEffect::FirstHit: return GameText::WeaponWave(Character);
	case EWeaponEffect::WideFourth: return GameText::WeaponFullChain(Character);
	case EWeaponEffect::Execute: return GameText::WeaponHarvest(Character, FMath::RoundToInt32((HarvestArea - 1.f) * 100.f));
	default: return FString();
	}
}

void FWeaponSim::Reset(EWeaponEffect InEffect, bool bInSignature)
{
	bSignature = bInSignature;
	Fusion = EHordeFusion::None;
	Effect = InEffect;
	Attacks = 0;
}

FWeaponAttack FWeaponSim::NextAttack(bool bFullChain)
{
	++Attacks;
	FWeaponAttack Attack;
	const int32 WideEvery = bSignature && bFullChain ? WeaponRules::WideEveryFullChain : WeaponRules::WideEvery;
	if (Effect == EWeaponEffect::WideFourth && Attacks % WideEvery == 0) { Attack.Area = WeaponRules::WideFactor; }
	Attack.bFullCircle = Effect == EWeaponEffect::FullCircleFifth && Attacks % WeaponRules::FullCircleEvery == 0;
	Attack.bWave = bSignature && Effect == EWeaponEffect::FirstHit && Attacks % WeaponRules::WaveEvery == 0;
	switch (Fusion)
	{
	case EHordeFusion::Daybreak:
		Attack.bWave = true;
		Attack.bWaveAround = true;
		break;
	case EHordeFusion::WallOfSound:
		Attack.Echoes = FusionRules::Echoes;
		break;
	case EHordeFusion::WildGarden:
		Attack.bFullCircle = true;
		Attack.Area *= FusionRules::GardenArea;
		break;
	case EHordeFusion::Noon:
		Attack.bWave = true;
		Attack.WaveDamage = FusionRules::NoonDamage;
		break;
	case EHordeFusion::Solo:
	case EHordeFusion::HarvestMoon:
		if (Attacks % FusionRules::HeavyEvery == 0) { Attack.Damage = FusionRules::HeavyDamage; }
		break;
	default: break;
	}
	return Attack;
}

float FWeaponSim::GetSweepHeal(int32 Kills) const
{
	return Effect == EWeaponEffect::SweepHeal && Kills >= WeaponRules::SweepHealKills ? WeaponRules::SweepHealShare : 0.f;
}

FHordeHitBonus FWeaponSim::GetHitBonus() const
{
	FHordeHitBonus Bonus;
	if (Effect == EWeaponEffect::FirstHit) { Bonus.FirstHit = WeaponRules::FirstHitDamage; }
	if (Effect == EWeaponEffect::Execute) { Bonus.ExecuteBelow = WeaponRules::ExecuteBelow; }
	return Bonus;
}
