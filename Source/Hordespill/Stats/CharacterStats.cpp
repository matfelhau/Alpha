#include "CharacterStats.h"

#include "../BeatClock.h"
#include "../ChordSim.h"
#include "../Evner/InkSim.h"
#include "../Evner/NightSim.h"
#include "../Evner/PetalSim.h"
#include "../Evner/RainSim.h"
#include "../HordespillTypes.h"
#include "../SlashSim.h"
#include "../Upgrades/UpgradeSim.h"
#include "Math/RandomStream.h"

FUpgradeFactors CharacterStats::WithCharacter(FUpgradeFactors Factors, const FHordeCharacterStats& Stats)
{
	Factors.MaxHealth *= Stats.Health;
	Factors.MoveSpeed *= Stats.MoveSpeed;
	Factors.CritChance += Stats.CritChance;
	Factors.CritDamage = Stats.CritDamage;
	return Factors;
}

TArray<FHordeStatLine> CharacterStats::Read(const FHordeCharacter& Character, EHordeElement Element, const FHordeWeaponStats& Weapon)
{
	TArray<FHordeStatLine> Lines;
	Lines.Add({ EHordeStat::Health, Hordespill::PlayerMaxHealth * Character.Stats.Health, 0.f });
	auto AddAttack = [&Lines, &Weapon](float Damage, float PerSecond, float Radius)
	{
		Lines.Add({ EHordeStat::Attack, Damage, Damage * (Weapon.Damage - 1.f) });
		Lines.Add({ EHordeStat::AttackSpeed, PerSecond, PerSecond * (Weapon.AttackSpeed - 1.f) });
		Lines.Add({ EHordeStat::Reach, Radius / 100.f, Radius / 100.f * (Weapon.Area - 1.f) });
	};
	// Grunnangrepet er det foerste i listen. Tallene hentes der angrepet selv leser dem.
	const FName Attack = Character.Abilities.Num() > 0 ? Character.Abilities[0] : FName();
	if (Attack == TEXT("PowerChord"))
	{
		const FChordSettings Chord;
		AddAttack(Chord.Damage, 1.f / FBeatClock().GetBeatLength(), Chord.MaxRadius);
	}
	else if (Attack == TEXT("PetalRing"))
	{
		const FPetalRingSettings Petals;
		AddAttack(Petals.Damage, 1.f / Petals.Interval, Petals.EndRadius);
	}
	else if (Attack == TEXT("Drizzle"))
	{
		const FDrizzleSettings Rain;
		AddAttack(Rain.Damage, 1.f / Rain.Interval, Rain.Range);
	}
	else if (Attack == TEXT("Nightfall"))
	{
		const FNightfallSettings Night;
		AddAttack(Night.Damage, 1.f / Night.Interval, Night.Radius);
	}
	else if (Attack == TEXT("LongStroke"))
	{
		const FLongStrokeSettings Ink;
		AddAttack(Ink.Damage, 1.f / Ink.Interval, Ink.Length);
	}
	else if (Attack == TEXT("RadiantArc") || Attack == TEXT("Reap") || Attack == TEXT("FlareKick"))
	{
		const FSlashSettings Slash = Attack == TEXT("Reap") ? SlashNumbers::GetReap() : Attack == TEXT("FlareKick") ? SlashNumbers::GetKick() : SlashNumbers::GetArc(Element);
		AddAttack(Slash.Damage, 1.f / Slash.Interval, Slash.Radius);
	}
	Lines.Add({ EHordeStat::MoveSpeed, Hordespill::PlayerSpeed / 100.f * Character.Stats.MoveSpeed, 0.f });
	Lines.Add({ EHordeStat::CritChance, Character.Stats.CritChance, 0.f });
	Lines.Add({ EHordeStat::CritDamage, Character.Stats.CritDamage, 0.f });
	return Lines;
}

const FHordeStatLine* CharacterStats::Find(const TArray<FHordeStatLine>& Lines, EHordeStat Stat)
{
	return Lines.FindByPredicate([Stat](const FHordeStatLine& Line) { return Line.Stat == Stat; });
}

float CharacterStats::RollCrit(FRandomStream& Random, const FUpgradeFactors& Factors)
{
	return Factors.CritChance > 0.f && Random.FRand() < Factors.CritChance ? FMath::Max(1.f, Factors.CritDamage) : 1.f;
}
