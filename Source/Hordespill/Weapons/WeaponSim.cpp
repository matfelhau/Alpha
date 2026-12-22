#include "WeaponSim.h"

#include "../GameText.h"

EWeaponEffect WeaponRules::GetEffect(FName Weapon)
{
	if (Weapon == TEXT("heartbreaker")) { return EWeaponEffect::WideFourth; }
	if (Weapon == TEXT("dawnless")) { return EWeaponEffect::FullCircleFifth; }
	if (Weapon == TEXT("wayside")) { return EWeaponEffect::SweepHeal; }
	return EWeaponEffect::None;
}

FString WeaponRules::GetText(EWeaponEffect Effect)
{
	switch (Effect)
	{
	case EWeaponEffect::WideFourth: return GameText::WeaponWideFourth;
	case EWeaponEffect::FullCircleFifth: return GameText::WeaponFullCircleFifth;
	case EWeaponEffect::SweepHeal: return GameText::WeaponSweepHeal(SweepHealKills);
	default: return FString();
	}
}

void FWeaponSim::Reset(EWeaponEffect InEffect)
{
	Effect = InEffect;
	Attacks = 0;
}

FWeaponAttack FWeaponSim::NextAttack()
{
	++Attacks;
	FWeaponAttack Attack;
	if (Effect == EWeaponEffect::WideFourth && Attacks % WeaponRules::WideEvery == 0) { Attack.Area = WeaponRules::WideFactor; }
	Attack.bFullCircle = Effect == EWeaponEffect::FullCircleFifth && Attacks % WeaponRules::FullCircleEvery == 0;
	return Attack;
}

float FWeaponSim::GetSweepHeal(int32 Kills) const
{
	return Effect == EWeaponEffect::SweepHeal && Kills >= WeaponRules::SweepHealKills ? WeaponRules::SweepHealShare : 0.f;
}
