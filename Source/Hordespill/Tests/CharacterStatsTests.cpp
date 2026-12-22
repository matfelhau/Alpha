#include "../ChordSim.h"
#include "../Evner/InkSim.h"
#include "../Evner/NightSim.h"
#include "../Evner/PetalSim.h"
#include "../Evner/RainSim.h"
#include "../GameText.h"
#include "../HordeRoster.h"
#include "../Meny/MenyFigurer.h"
#include "../Meny/MenyFlyt.h"
#include "../Meny/MenyMelding.h"
#include "../Meny/StatSide.h"
#include "../SlashSim.h"
#include "../Stats/CharacterStats.h"
#include "../Upgrades/UpgradeSim.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace StatsTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	float Get(const TArray<FHordeStatLine>& Lines, EHordeStat Stat)
	{
		const FHordeStatLine* Line = CharacterStats::Find(Lines, Stat);
		return Line ? Line->GetTotal() : -1.f;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatsFactorTest, "Hordespill.Stats.FigurenVirkerIRunden", StatsTest::Flags)
bool FStatsFactorTest::RunTest(const FString&)
{
	FHordeCharacterStats Stats;
	Stats.Health = 1.25f;
	Stats.MoveSpeed = 0.9f;
	Stats.CritChance = 0.15f;
	Stats.CritDamage = 2.f;
	FUpgradeFactors Cards;
	Cards.Damage = 1.4f;
	Cards.MaxHealth = 1.2f;
	const FUpgradeFactors Both = CharacterStats::WithCharacter(Cards, Stats);
	TestEqual(TEXT("Livet ganges med kortene"), Both.MaxHealth, 1.5f, 0.001f);
	TestEqual(TEXT("Farten"), Both.MoveSpeed, 0.9f, 0.001f);
	TestEqual(TEXT("Skaden er uroert"), Both.Damage, 1.4f, 0.001f);
	TestTrue(TEXT("Krit"), Both.CritChance == 0.15f && Both.CritDamage == 2.f);
	TestEqual(TEXT("Uten figur er ingenting kritisk"), FUpgradeFactors().CritChance, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatsCritTest, "Hordespill.Stats.Krit", StatsTest::Flags)
bool FStatsCritTest::RunTest(const FString&)
{
	FRandomStream Random(7);
	FUpgradeFactors Factors;
	Factors.CritDamage = 2.f;
	auto Count = [&]
	{
		int32 Crits = 0;
		for (int32 Index = 0; Index < 10000; ++Index)
		{
			const float Factor = CharacterStats::RollCrit(Random, Factors);
			if (Factor == 2.f) { ++Crits; }
			else if (Factor != 1.f) { AddError(TEXT("Enten vanlig eller kritisk")); }
		}
		return Crits;
	};
	TestEqual(TEXT("Aldri uten sjanse"), Count(), 0);
	Factors.CritChance = 1.f;
	TestEqual(TEXT("Alltid med full sjanse"), Count(), 10000);
	Factors.CritChance = 0.15f;
	const int32 Some = Count();
	TestTrue(TEXT("Omtrent 15 av 100"), Some > 1350 && Some < 1650);
	Factors.CritChance = 1.f;
	Factors.CritDamage = 0.5f;
	TestEqual(TEXT("Kritisk er aldri svakere"), CharacterStats::RollCrit(Random, Factors), 1.f);

	// Slaget trekkes en gang, og alle i ringen faar det samme.
	FChordSim Chord;
	Chord.Play(FVector2f(0.f, 0.f), 1, 0.f, 1.f, 2.f);
	Chord.Play(FVector2f(0.f, 0.f), 2, 0.f);
	FPetalRingSim Petals;
	Petals.Launch(1.f, 2.f);
	Petals.Launch(1.f);
	TestTrue(TEXT("Kronbladene ogsaa"), Petals.GetWaves()[0].Power == 2.f && Petals.GetWaves()[1].Power == 1.f);
	TestTrue(TEXT("Ringen husker det"), Chord.GetRings()[0].Power == 2.f && Chord.GetRings()[1].Power == 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatsReadTest, "Hordespill.Stats.TalleneErDeSammeSomIRunden", StatsTest::Flags)
bool FStatsReadTest::RunTest(const FString&)
{
	using namespace StatsTest;
	const UHordeRoster& Roster = UHordeRoster::Get();
	const FHordeCharacter* Aurora = Roster.Find(TEXT("aurora"));
	const FHordeCharacter* Lyric = Roster.Find(TEXT("lyric"));
	const FHordeCharacter* Juniper = Roster.Find(TEXT("juniper"));
	if (!TestTrue(TEXT("Figurene finnes"), Aurora && Lyric && Juniper)) { return false; }

	const FSlashSettings Arc = SlashNumbers::GetArc(EHordeElement::Fire);
	TArray<FHordeStatLine> Lines = CharacterStats::Read(*Aurora, EHordeElement::Fire, FHordeWeaponStats());
	TestEqual(TEXT("Alle tallene"), Lines.Num(), static_cast<int32>(EHordeStat::Count));
	for (int32 Index = 0; Index < Lines.Num(); ++Index) { TestTrue(TEXT("i fast rekkefoelge"), static_cast<int32>(Lines[Index].Stat) == Index && Lines[Index].Weapon == 0.f && Lines[Index].Base > 0.f); }
	TestEqual(TEXT("Skaden til Radiant Arc"), Get(Lines, EHordeStat::Attack), Arc.Damage, 0.001f);
	TestEqual(TEXT("Rekkevidden i meter"), Get(Lines, EHordeStat::Reach), Arc.Radius / 100.f, 0.001f);
	TestTrue(TEXT("Elementet endrer angrepet"), Get(CharacterStats::Read(*Aurora, EHordeElement::Sound, FHordeWeaponStats()), EHordeStat::Attack) != Arc.Damage);
	TestEqual(TEXT("Lyric"), Get(CharacterStats::Read(*Lyric, EHordeElement::Sound, FHordeWeaponStats()), EHordeStat::Attack), FChordSettings().Damage, 0.001f);
	TestEqual(TEXT("Juniper"), Get(CharacterStats::Read(*Juniper, EHordeElement::Bloom, FHordeWeaponStats()), EHordeStat::Attack), SlashNumbers::GetReap().Damage, 0.001f);

	const FHordeCharacter* Tamsin = Roster.Find(TEXT("tamsin"));
	const FHordeCharacter* Clementine = Roster.Find(TEXT("clementine"));
	if (!TestTrue(TEXT("De to neste finnes"), Tamsin && Clementine)) { return false; }
	TestEqual(TEXT("Flare Kick"), Get(CharacterStats::Read(*Tamsin, EHordeElement::Fire, FHordeWeaponStats()), EHordeStat::Attack), SlashNumbers::GetKick().Damage, 0.001f);
	TestEqual(TEXT("Petal Ring"), Get(CharacterStats::Read(*Clementine, EHordeElement::Bloom, FHordeWeaponStats()), EHordeStat::Attack), FPetalRingSettings().Damage, 0.001f);
	const TPair<const TCHAR*, float> Others[] = { { TEXT("isolde"), FDrizzleSettings().Damage }, { TEXT("sable"), FNightfallSettings().Damage }, { TEXT("odette"), FLongStrokeSettings().Damage } };
	for (const TPair<const TCHAR*, float>& Other : Others)
	{
		const FHordeCharacter* Character = Roster.Find(Other.Key);
		if (TestNotNull(Other.Key, Character)) { TestEqual(Other.Key, Get(CharacterStats::Read(*Character, Character->Element, FHordeWeaponStats()), EHordeStat::Attack), Other.Value, 0.001f); }
	}
	FNightfallSim Fans;
	Fans.Launch(FVector2f(0.f, 0.f), FVector2f(1.f, 0.f), 1.f, 2.f);
	Fans.LaunchHelper(FVector2f(0.f, 0.f), 1.f);
	TestTrue(TEXT("Bare viften hennes blir kritisk"), Fans.GetFans()[0].Strength == 2.f && Fans.GetFans()[1].Strength == 1.f);
	FLongStrokeSim Strokes;
	Strokes.Paint(FVector2f(0.f, 0.f), FVector2f(1.f, 0.f), 1.f, 2.f);
	TestEqual(TEXT("Et kritisk stroek"), Strokes.GetStrokes()[0].Strength, 2.f);

	FHordeWeaponStats Weapon;
	Weapon.Damage = 1.5f;
	Lines = CharacterStats::Read(*Aurora, EHordeElement::Fire, Weapon);
	const FHordeStatLine* Attack = CharacterStats::Find(Lines, EHordeStat::Attack);
	TestTrue(TEXT("Vaapenet vises for seg"), Attack && FMath::IsNearlyEqual(Attack->Weapon, Arc.Damage * 0.5f, 0.001f) && FMath::IsNearlyEqual(Attack->GetTotal(), Arc.Damage * 1.5f, 0.001f));

	FHordeCharacter New;
	Lines = CharacterStats::Read(New, EHordeElement::Fire, FHordeWeaponStats());
	TestTrue(TEXT("Uten angrep mangler bare angrepstallene"), Lines.Num() == 4 && !CharacterStats::Find(Lines, EHordeStat::Attack));

	for (const FHordeCharacter& Character : Roster.GetCharacters())
	{
		const FHordeCharacterStats& Stats = Character.Stats;
		TestTrue(Character.Name + TEXT(" har brukbare tall"), Stats.Health >= 0.5f && Stats.Health <= 2.f && Stats.MoveSpeed >= 0.7f && Stats.MoveSpeed <= 1.4f && Stats.CritChance >= 0.f && Stats.CritChance <= 0.5f && Stats.CritDamage >= 1.f && Stats.CritDamage <= 3.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatsTextTest, "Hordespill.Stats.Tekst", StatsTest::Flags)
bool FStatsTextTest::RunTest(const FString&)
{
	TestEqual(TEXT("Skade"), StatSide::Format(EHordeStat::Attack, 16.6f), FString(TEXT("17")));
	TestEqual(TEXT("Fart paa angrepet"), StatSide::Format(EHordeStat::AttackSpeed, 1.8181f), FString(TEXT("1.82 / s")));
	TestEqual(TEXT("Rekkevidde"), StatSide::Format(EHordeStat::Reach, 2.6f), FString(TEXT("2.6 m")));
	TestEqual(TEXT("Krit"), StatSide::Format(EHordeStat::CritDamage, 1.5f), FString(TEXT("150%")));
	TestEqual(TEXT("Vaapen som ikke gir noe"), StatSide::FormatWeapon({ EHordeStat::Attack, 10.f, 0.f }), FString());
	TestEqual(TEXT("Vaapen som gir"), StatSide::FormatWeapon({ EHordeStat::Attack, 10.f, 3.f }), FString(TEXT("+3")));
	TestEqual(TEXT("Vaapen som tar"), StatSide::FormatWeapon({ EHordeStat::Reach, 3.f, -0.5f }), FString(TEXT("-0.5 m")));
	for (int32 Index = 0; Index < static_cast<int32>(EHordeStat::Count); ++Index)
	{
		const EHordeStat Stat = static_cast<EHordeStat>(Index);
		TestTrue(TEXT("Alle har navn og tegn"), FCString::Strlen(StatSide::GetName(Stat)) > 0 && !StatSide::GetIcon(Stat).IsNone());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStatsCompareTest, "Hordespill.Stats.Compare", StatsTest::Flags)
bool FStatsCompareTest::RunTest(const FString&)
{
	const TArray<int32> Many = { 0, 1, 3, 4, 6 };
	TestTrue(TEXT("Fra starten"), StatSide::GetColumns(Many, 0) == TArray<int32>({ 0, 1, 3 }));
	TestTrue(TEXT("Den markerte i midten"), StatSide::GetColumns(Many, 3) == TArray<int32>({ 1, 3, 4 }));
	TestTrue(TEXT("Fullt ogsaa paa slutten"), StatSide::GetColumns(Many, 6) == TArray<int32>({ 3, 4, 6 }));
	TestEqual(TEXT("Faa figurer"), StatSide::GetColumns({ 2 }, 2).Num(), 1);
	TestEqual(TEXT("Ingen figurer"), StatSide::GetColumns({}, 0).Num(), 0);
	TestEqual(TEXT("Hopper over dem uten tall"), StatSide::Step(Many, 1, 1), 3);
	TestEqual(TEXT("Rundt i endene"), StatSide::Step(Many, 0, -1), 6);
	TestEqual(TEXT("Fra en uten tall"), StatSide::Step(Many, 2, 1), 0);
	for (const int32 Figure : StatSide::GetComparable()) { TestFalse(TEXT("Bare bestemte figurer"), MenyFigurer::All()[Figure].bUndecided); }

	TestEqual(TEXT("Den midterste staar nesten midt i bildet"), StatSide::GetPlace(1), 0.0, 1.0);
	TestTrue(TEXT("Fra venstre mot hoeyre"), StatSide::GetPlace(0) < StatSide::GetPlace(1) && StatSide::GetPlace(1) < StatSide::GetPlace(2));

	FMenyFlyt Flow;
	Flow.Confirm();
	Flow.Choose(EMenyvalg::Characters);
	const TOptional<EMenyfane> Stats = MenyMelding::GetTab(TEXT("stats"));
	if (!TestTrue(TEXT("Fanen er meldt inn"), Stats.IsSet())) { return false; }
	TestTrue(TEXT("Rett etter Overview"), FMenyFlyt::GetTabs()[1] == Stats.GetValue());
	Flow.ShowTab(Stats.GetValue());
	Flow.Open(TEXT("compare"));
	const TOptional<EMenyside> Compare = MenyMelding::GetSide(TEXT("compare"));
	TestTrue(TEXT("Aapen"), Compare.IsSet() && Flow.GetSide() == Compare.GetValue());
	Flow.Back();
	TestTrue(TEXT("Esc gaar til fanen man kom fra"), Flow.GetSide() == EMenyside::Characters && Flow.GetTab() == Stats.GetValue());
	Flow.Back();
	TestTrue(TEXT("og saa til hovedmenyen"), Flow.GetSide() == EMenyside::Main);
	return true;
}

#endif
