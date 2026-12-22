#include "../ChordSim.h"
#include "../HordeRoster.h"
#include "../SlashSim.h"
#include "../Weapons/WeaponSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace WeaponTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FHordeHitBonus BonusOf(EWeaponEffect Effect)
	{
		FWeaponSim Weapon;
		Weapon.Reset(Effect);
		return Weapon.GetHitBonus();
	}

	/** Ett angrep som treffer alt innen 300 cm fra origo. */
	void Attack(FHordeSim& Horde, float Damage, EHordeDamage Source = EHordeDamage::Basic)
	{
		TBitArray<> Struck;
		Struck.Init(false, FHordeSim::MaxSlots);
		Horde.HitInCircle(FVector2f(0.f, 0.f), 300.f, Damage, 0.f, EHordeEffect::None, Struck, [](const FHordeSimHit&) {}, Source);
	}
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponSweepTest, "Hordespill.Vaapen.DawnlessSveipTrefferBakfra", WeaponTest::Flags)
bool FWeaponSweepTest::RunTest(const FString&)
{
	for (const FSlashSettings& Settings : { SlashNumbers::GetArc(EHordeElement::Fire), SlashNumbers::GetReap() })
	{
		FWeaponSim Weapon;
		Weapon.Reset(EWeaponEffect::FullCircleFifth);
		FSlashSim Slash;
		Slash.Reset();
		const FVector2f Behind(Settings.Radius * -0.8f, 0.f);
		for (int32 Number = 1; Number <= 15; ++Number)
		{
			Slash.TickTrigger(10.f, true, FVector2f(1.f, 0.f), Settings);
			const float Radius = Slash.GetSwing().Radius;
			Slash.Strengthen(Weapon.NextAttack());
			TestEqual(FString::Printf(TEXT("Sveip %d bakfra"), Number), Slash.IsInArc(Behind, Hordespill::EnemyRadius), Number % 5 == 0);
			TestTrue(TEXT("Foran treffes alltid"), Slash.IsInArc(Behind * -1.f, Hordespill::EnemyRadius));
			TestEqual(TEXT("Samme rekkevidde"), Slash.GetSwing().Radius, Radius);
		}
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponFirstHitTest, "Hordespill.Vaapen.FirstLightDoblerFoersteTreff", WeaponTest::Flags)
bool FWeaponFirstHitTest::RunTest(const FString&)
{
	FHordeSim Horde(1);
	Horde.SetHitBonus(WeaponTest::BonusOf(EWeaponEffect::FirstHit));
	Horde.AddEnemy(FVector2f(200.f, 0.f), EHordeKind::Thornback);
	const float Full = Horde.GetState(0).Health;
	WeaponTest::Attack(Horde, 10.f, EHordeDamage::Trail);
	TestEqual(TEXT("Sporet er ikke et grunnangrep"), Horde.GetState(0).Health, Full - 10.f);
	WeaponTest::Attack(Horde, 10.f);
	TestEqual(TEXT("Det foerste treffet er dobbelt"), Horde.GetState(0).Health, Full - 30.f);
	WeaponTest::Attack(Horde, 10.f);
	TestEqual(TEXT("Det neste er vanlig"), Horde.GetState(0).Health, Full - 40.f);
	Horde.AddEnemy(FVector2f(-200.f, 0.f), EHordeKind::Thornback);
	WeaponTest::Attack(Horde, 10.f);
	TestEqual(TEXT("Hver fiende har sitt eget foerste treff"), Horde.GetState(1).Health, Full - 20.f);

	Horde.Reset(2);
	Horde.AddEnemy(FVector2f(200.f, 0.f), EHordeKind::Thornback);
	WeaponTest::Attack(Horde, 10.f);
	TestEqual(TEXT("Vaapenet er med inn i neste runde"), Horde.GetState(0).Health, Full - 20.f);
	Horde.SetHitBonus(WeaponTest::BonusOf(EWeaponEffect::None));
	Horde.Reset(3);
	Horde.AddEnemy(FVector2f(200.f, 0.f), EHordeKind::Thornback);
	WeaponTest::Attack(Horde, 10.f);
	TestEqual(TEXT("Uten vaapenet er treffet vanlig"), Horde.GetState(0).Health, Full - 10.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponExecuteTest, "Hordespill.Vaapen.LastHarvestDreperSvakeMenIkkeBosser", WeaponTest::Flags)
bool FWeaponExecuteTest::RunTest(const FString&)
{
	auto HealthAfter = [](EHordeKind Kind, float ShareLost, EWeaponEffect Effect, EHordeDamage Source)
	{
		FHordeSim Horde(1);
		Horde.SetHitBonus(WeaponTest::BonusOf(Effect));
		Horde.AddEnemy(FVector2f(200.f, 0.f), Kind);
		WeaponTest::Attack(Horde, Horde.GetState(0).MaxHealth * ShareLost, Source);
		return Horde.GetState(0).Health / Horde.GetState(0).MaxHealth;
	};
	TestEqual(TEXT("10 % igjen er doedt"), HealthAfter(EHordeKind::Thornback, 0.9f, EWeaponEffect::Execute, EHordeDamage::Basic), 0.f);
	TestTrue(TEXT("20 % igjen lever"), HealthAfter(EHordeKind::Thornback, 0.8f, EWeaponEffect::Execute, EHordeDamage::Basic) > 0.15f);
	TestTrue(TEXT("Bare grunnangrep"), HealthAfter(EHordeKind::Thornback, 0.9f, EWeaponEffect::Execute, EHordeDamage::Trail) > 0.f);
	TestTrue(TEXT("Uten vaapenet lever den"), HealthAfter(EHordeKind::Thornback, 0.9f, EWeaponEffect::None, EHordeDamage::Basic) > 0.f);
	TestTrue(TEXT("The Bellwether lever"), HealthAfter(EHordeKind::Bellwether, 0.95f, EWeaponEffect::Execute, EHordeDamage::Basic) > 0.f);
	TestTrue(TEXT("Mother Lantern lever"), HealthAfter(EHordeKind::MotherLantern, 0.95f, EWeaponEffect::Execute, EHordeDamage::Basic) > 0.f);

	FHordeSim Horde(1);
	Horde.SetHitBonus(WeaponTest::BonusOf(EWeaponEffect::Execute));
	Horde.AddEnemy(FVector2f(200.f, 0.f), EHordeKind::Thornback);
	const float Full = Horde.GetState(0).MaxHealth;
	WeaponTest::Attack(Horde, Full * 0.9f);
	TestEqual(TEXT("Ett drap"), Horde.GetKillCount(), 1);
	TestTrue(TEXT("Skaden telles som livet den mistet"), FMath::IsNearlyEqual(Horde.GetDamageDone(EHordeDamage::Basic), static_cast<double>(Full), 0.01));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponPushTest, "Hordespill.Vaapen.GarageDaysDytterLenger", WeaponTest::Flags)
bool FWeaponPushTest::RunTest(const FString&)
{
	auto Pushed = [](EWeaponEffect Effect)
	{
		FWeaponSim Weapon;
		Weapon.Reset(Effect);
		FHordeSim Horde(1);
		Horde.AddEnemy(FVector2f(200.f, 0.f));
		TBitArray<> Struck;
		Struck.Init(false, FHordeSim::MaxSlots);
		Horde.HitInCircle(FVector2f(0.f, 0.f), 300.f, 1.f, FChordSettings().Knockback * Weapon.GetKnockback(), EHordeEffect::None, Struck, [](const FHordeSimHit&) {});
		// Kort nok til at den ikke rekker aa komme tilbake.
		for (int32 Frame = 0; Frame < 12; ++Frame) { Horde.Step(1.f / 60.f, FVector2f(0.f, 0.f), true); }
		return static_cast<float>(Horde.GetPosition(0).X);
	};
	TestTrue(TEXT("Minst 60 cm lenger bort"), Pushed(EWeaponEffect::Push) > Pushed(EWeaponEffect::None) + 60.f);
	TestEqual(TEXT("Andre vaapen dytter som foer"), Pushed(EWeaponEffect::WideFourth), Pushed(EWeaponEffect::None));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponTextTest, "Hordespill.Vaapen.TekstBareForEffekterSomVirker", WeaponTest::Flags)
bool FWeaponTextTest::RunTest(const FString&)
{
	TestTrue(TEXT("Heartbreaker"), WeaponRules::GetEffect(TEXT("heartbreaker")) == EWeaponEffect::WideFourth);
	TestTrue(TEXT("Dawnless"), WeaponRules::GetEffect(TEXT("dawnless")) == EWeaponEffect::FullCircleFifth);
	TestTrue(TEXT("Wayside"), WeaponRules::GetEffect(TEXT("wayside")) == EWeaponEffect::SweepHeal);
	TestTrue(TEXT("First Light"), WeaponRules::GetEffect(TEXT("first-light")) == EWeaponEffect::FirstHit);
	TestTrue(TEXT("Last Harvest"), WeaponRules::GetEffect(TEXT("last-harvest")) == EWeaponEffect::Execute);
	TestTrue(TEXT("Garage Days"), WeaponRules::GetEffect(TEXT("garage-days")) == EWeaponEffect::Push);
	TestTrue(TEXT("Uten vaapen"), WeaponRules::GetEffect(FName()) == EWeaponEffect::None);
	for (const FHordeWeapon& Weapon : UHordeRoster::Get().GetWeapons())
	{
		const EWeaponEffect Effect = WeaponRules::GetEffect(Weapon.Id);
		TestEqual(Weapon.Id.ToString() + TEXT(" har tekst bare naar effekten finnes"), WeaponRules::GetText(Effect).IsEmpty(), Effect == EWeaponEffect::None);
	}
	return true;
}

#endif
