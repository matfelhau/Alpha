#include "../ChordSim.h"
#include "../HordeRoster.h"
#include "../Weapons/WeaponSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace WeaponTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponWideTest, "Hordespill.Vaapen.HeartbreakerHvertFjerdeErBredt", WeaponTest::Flags)
bool FWeaponWideTest::RunTest(const FString&)
{
	FWeaponSim Weapon;
	Weapon.Reset(EWeaponEffect::WideFourth);
	for (int32 Number = 1; Number <= 12; ++Number)
	{
		const FWeaponAttack Attack = Weapon.NextAttack();
		TestEqual(FString::Printf(TEXT("Angrep %d"), Number), Attack.Area, Number % 4 == 0 ? 2.f : 1.f);
		TestFalse(TEXT("Gaar ikke rundt"), Attack.bFullCircle);
	}
	Weapon.NextAttack();
	Weapon.NextAttack();
	Weapon.Reset(EWeaponEffect::WideFourth);
	for (int32 Number = 1; Number <= 3; ++Number) { TestFalse(TEXT("Ny runde teller fra null"), Weapon.NextAttack().IsSpecial()); }
	TestTrue(TEXT("Det fjerde kommer igjen"), Weapon.NextAttack().IsSpecial());

	// Ringen naar dobbelt saa langt.
	FChordSim Rings;
	Rings.Play(FVector2f(0.f, 0.f), 0, 10.f, 1.f);
	Rings.Play(FVector2f(0.f, 0.f), 1, 10.f, WeaponRules::WideFactor);
	TestEqual(TEXT("Dobbel radius"), Rings.GetRadius(Rings.GetRings()[1]), 2.f * Rings.GetRadius(Rings.GetRings()[0]));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponCircleTest, "Hordespill.Vaapen.DawnlessHvertFemteGaarRundt", WeaponTest::Flags)
bool FWeaponCircleTest::RunTest(const FString&)
{
	FWeaponSim Weapon;
	Weapon.Reset(EWeaponEffect::FullCircleFifth);
	for (int32 Number = 1; Number <= 15; ++Number)
	{
		const FWeaponAttack Attack = Weapon.NextAttack();
		TestEqual(FString::Printf(TEXT("Angrep %d"), Number), Attack.bFullCircle, Number % 5 == 0);
		TestEqual(TEXT("Like langt som foer"), Attack.Area, 1.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponHealTest, "Hordespill.Vaapen.WaysideGirLittLiv", WeaponTest::Flags)
bool FWeaponHealTest::RunTest(const FString&)
{
	FWeaponSim Weapon;
	Weapon.Reset(EWeaponEffect::SweepHeal);
	TestEqual(TEXT("Ingen drap"), Weapon.GetSweepHeal(0), 0.f);
	TestEqual(TEXT("For faa drap"), Weapon.GetSweepHeal(WeaponRules::SweepHealKills - 1), 0.f);
	TestEqual(TEXT("Nok drap"), Weapon.GetSweepHeal(WeaponRules::SweepHealKills), WeaponRules::SweepHealShare);
	TestEqual(TEXT("En hel horde gir ikke mer"), Weapon.GetSweepHeal(200), WeaponRules::SweepHealShare);
	for (int32 Number = 0; Number < 20; ++Number) { TestFalse(TEXT("Angrepene er som foer"), Weapon.NextAttack().IsSpecial()); }
	Weapon.Reset(EWeaponEffect::FullCircleFifth);
	TestEqual(TEXT("Bare Wayside gir liv"), Weapon.GetSweepHeal(200), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponTextTest, "Hordespill.Vaapen.TekstBareForEffekterSomVirker", WeaponTest::Flags)
bool FWeaponTextTest::RunTest(const FString&)
{
	TestTrue(TEXT("Heartbreaker"), WeaponRules::GetEffect(TEXT("heartbreaker")) == EWeaponEffect::WideFourth);
	TestTrue(TEXT("Dawnless"), WeaponRules::GetEffect(TEXT("dawnless")) == EWeaponEffect::FullCircleFifth);
	TestTrue(TEXT("Wayside"), WeaponRules::GetEffect(TEXT("wayside")) == EWeaponEffect::SweepHeal);
	TestTrue(TEXT("Uten vaapen"), WeaponRules::GetEffect(FName()) == EWeaponEffect::None);
	for (const FHordeWeapon& Weapon : UHordeRoster::Get().GetWeapons())
	{
		const EWeaponEffect Effect = WeaponRules::GetEffect(Weapon.Id);
		TestEqual(Weapon.Id.ToString() + TEXT(" har tekst bare naar effekten finnes"), WeaponRules::GetText(Effect).IsEmpty(), Effect == EWeaponEffect::None);
	}
	return true;
}

#endif
