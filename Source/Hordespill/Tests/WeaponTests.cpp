#include "../ChordSim.h"
#include "../HordeRoster.h"
#include "../SlashSim.h"
#include "../Weapons/WaveSim.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponWaveTest, "Hordespill.Vaapen.FirstLightBoelgeBareForAurora", WeaponTest::Flags)
bool FWeaponWaveTest::RunTest(const FString&)
{
	FWeaponSim Own;
	FWeaponSim Borrowed;
	FWeaponSim Other;
	Own.Reset(EWeaponEffect::FirstHit, true);
	Borrowed.Reset(EWeaponEffect::FirstHit);
	Other.Reset(EWeaponEffect::WideFourth, true);
	for (int32 Number = 1; Number <= 9; ++Number)
	{
		TestEqual(FString::Printf(TEXT("Sveip %d"), Number), Own.NextAttack().bWave, Number % 3 == 0);
		TestFalse(TEXT("Ikke for andre figurer"), Borrowed.NextAttack().bWave);
		TestFalse(TEXT("Ikke fra andre vaapen"), Other.NextAttack().bWave);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponWaveHitTest, "Hordespill.Vaapen.BoelgenTrefferEnGangUtenforSveipet", WeaponTest::Flags)
bool FWeaponWaveHitTest::RunTest(const FString&)
{
	// Naer, midt i, ytterst, for langt unna, bak, og til siden for buen.
	const FVector2f Enemies[] = { FVector2f(100.f, 0.f), FVector2f(450.f, 0.f), FVector2f(700.f, 100.f), FVector2f(900.f, 0.f), FVector2f(-450.f, 0.f), FVector2f(0.f, 450.f) };
	const int32 Expected[] = { 0, 1, 1, 0, 0, 0 };
	for (const float Fps : { 2.f, 30.f, 60.f, 300.f })
	{
		FHordeSim Horde(3);
		for (const FVector2f& Enemy : Enemies) { Horde.AddEnemy(Enemy); }
		FWaveSim Wave;
		Wave.Reset();
		TestFalse(TEXT("Ingen boelge foer sveipet"), Wave.Step(1.f / Fps));
		Wave.Launch(FVector2f(0.f, 0.f), 0.f, FMath::DegreesToRadians(120.f), 300.f, 1.f);
		int32 Hits[6] = {};
		for (int32 Frame = 0; Frame < Fps + 2.f; ++Frame)
		{
			if (!Wave.Step(1.f / Fps)) { continue; }
			Horde.HitInCircle(Wave.GetCenter(), Wave.GetRadius(), 0.1f, 0.f, EHordeEffect::None, Wave.GetStruck(),
				[&Wave](const FVector2f& Offset, float Radius) { return Wave.Reaches(Offset, Radius); },
				[&](const FHordeSimHit& Hit)
				{
					for (int32 Index = 0; Index < 6; ++Index) { Hits[Index] += Hit.EnemyPosition == Enemies[Index] ? 1 : 0; }
				});
		}
		for (int32 Index = 0; Index < 6; ++Index) { TestEqual(FString::Printf(TEXT("Fiende %d ved %.0f FPS"), Index, Fps), Hits[Index], Expected[Index]); }
		TestFalse(TEXT("Boelgen er borte etter et sekund"), Wave.IsActive());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponOwnFigureTest, "Hordespill.Vaapen.EkstraBareTilEgenFigur", WeaponTest::Flags)
bool FWeaponOwnFigureTest::RunTest(const FString&)
{
	auto CountWide = [](EWeaponEffect Effect, bool bSignature, bool bFullChain)
	{
		FWeaponSim Weapon;
		Weapon.Reset(Effect, bSignature);
		int32 Wide = 0;
		for (int32 Attack = 0; Attack < 12; ++Attack) { Wide += Weapon.NextAttack(bFullChain).Area > 1.f ? 1 : 0; }
		return Wide;
	};
	TestEqual(TEXT("Full kjede hos Lyric: annenhver"), CountWide(EWeaponEffect::WideFourth, true, true), 6);
	TestEqual(TEXT("Uten full kjede: hver fjerde"), CountWide(EWeaponEffect::WideFourth, true, false), 3);
	TestEqual(TEXT("Hos en annen figur: hver fjerde"), CountWide(EWeaponEffect::WideFourth, false, true), 3);
	TestEqual(TEXT("Et annet vaapen faar ingenting av kjeden"), CountWide(EWeaponEffect::Push, true, true), 0);

	FWeaponSim Scythe;
	Scythe.Reset(EWeaponEffect::Execute, true);
	TestEqual(TEXT("Harvest hos Juniper"), Scythe.GetHarvestArea(), WeaponRules::HarvestArea);
	Scythe.Reset(EWeaponEffect::Execute, false);
	TestEqual(TEXT("Ikke hos andre"), Scythe.GetHarvestArea(), 1.f);
	Scythe.Reset(EWeaponEffect::SweepHeal, true);
	TestEqual(TEXT("Ikke med Wayside"), Scythe.GetHarvestArea(), 1.f);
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
	TestTrue(TEXT("Aurora faar vite om boelgen"), WeaponRules::GetSignatureText(EWeaponEffect::FirstHit, TEXT("Aurora")).Contains(TEXT("With Aurora")));
	TestTrue(TEXT("Lyric faar vite om Drop"), WeaponRules::GetSignatureText(EWeaponEffect::WideFourth, TEXT("Lyric")).Contains(TEXT("With Lyric")));
	TestTrue(TEXT("Juniper faar vite om Harvest"), WeaponRules::GetSignatureText(EWeaponEffect::Execute, TEXT("Juniper")).Contains(TEXT("25%")));
	TestTrue(TEXT("Dawnless har ikke noe ekstra"), WeaponRules::GetSignatureText(EWeaponEffect::FullCircleFifth, TEXT("Aurora")).IsEmpty());
	return true;
}

#endif
