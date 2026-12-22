#include "../Fiender/EnemyKinds.h"
#include "../HordeSim.h"
#include "../SoakedRules.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SoakedTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Player(2500.f, 0.f);

	void Hit(FHordeSim& Sim, EHordeEffect Effect, float Knockback = 0.f)
	{
		const FVector2f Point = Sim.GetPosition(0);
		Sim.HitAlongSegment(Point - FVector2f(1.f, 0.f), Point, 1.f, 0.f, Knockback, Effect);
	}

	/** Hvor langt den gaar mot spilleren. */
	float Walk(EHordeKind Kind, EHordeEffect Effect, float Seconds, float Fps = 60.f)
	{
		FHordeSim Sim(1);
		Sim.AddEnemy(FVector2f(-1000.f, 0.f), Kind);
		if (Effect != EHordeEffect::None) { Hit(Sim, Effect); }
		const float Start = Sim.GetPosition(0).X;
		const int32 Frames = FMath::RoundToInt(Seconds * Fps);
		for (int32 Index = 0; Index < Frames; ++Index) { Sim.Step(1.f / Fps, Player, true); }
		return Sim.GetPosition(0).X - Start;
	}

	/** Hvor langt det andre dyttet flytter den bakover, sett mot en som gaar i fred. */
	float PushLength(EHordeEffect First, EHordeEffect Second)
	{
		FHordeSim Sim(1);
		Sim.AddEnemy(FVector2f(1000.f, 0.f));
		Hit(Sim, First);
		Hit(Sim, Second, 400.f);
		const float Start = Sim.GetPosition(0).X;
		for (int32 Index = 0; Index < 18; ++Index) { Sim.Step(1.f / 60.f, FVector2f(-2500.f, 0.f), true); }
		return Sim.GetPosition(0).X - Start;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoakedSpeedTest, "Hordespill.Soaked.BremserMenHolderAldriFast", SoakedTest::Flags)
bool FSoakedSpeedTest::RunTest(const FString& Parameters)
{
	using namespace SoakedRules;
	TestEqual(TEXT("Toerr fiende gaar som foer"), GetSpeedFactor(0.f, 1.f, 1.f), 1.f);
	TestEqual(TEXT("Vaat fiende er tregere"), GetSpeedFactor(Time, 1.f, 1.f), 1.f - Slow);
	TestTrue(TEXT("Sterkere effekt bremser mer"), GetSpeedFactor(Time, 1.5f, 1.f) < GetSpeedFactor(Time, 1.f, 1.f));
	TestEqual(TEXT("Taket holder"), GetSpeedFactor(Time, 100.f, 1.f), 1.f - MaxSlow);
	TestTrue(TEXT("Store bremses mindre"), GetSpeedFactor(Time, 1.f, 0.3f) > GetSpeedFactor(Time, 1.f, 1.f));
	TestEqual(TEXT("Den som taaler alt, bremses ikke"), GetSpeedFactor(Time, 1.f, 0.f), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoakedDryTest, "Hordespill.Soaked.ToerkerUtenHopp", SoakedTest::Flags)
bool FSoakedDryTest::RunTest(const FString& Parameters)
{
	using namespace SoakedRules;
	float Before = GetSpeedFactor(Time, 1.f, 1.f);
	float Biggest = 0.f;
	bool bRises = true;
	for (int32 Step = 1; Step <= 240; ++Step)
	{
		const float Now = GetSpeedFactor(Time - Step / 60.f, 1.f, 1.f);
		bRises &= Now >= Before;
		Biggest = FMath::Max(Biggest, Now - Before);
		Before = Now;
	}
	TestTrue(TEXT("Farten kommer bare tilbake"), bRises);
	TestTrue(TEXT("Uten hopp"), Biggest < 0.02f);
	TestTrue(TEXT("Helt tilbake til slutt"), FMath::Abs(Before - 1.f) < 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoakedPushTest, "Hordespill.Soaked.ForsteTreffGirIkkeEkstraDytt", SoakedTest::Flags)
bool FSoakedPushTest::RunTest(const FString& Parameters)
{
	using namespace SoakedRules;
	TestEqual(TEXT("Toerr foer treffet"), GetPushFactor(0.f, 1.f), 1.f);
	TestEqual(TEXT("Vaat foer treffet"), GetPushFactor(1.f, 1.f), 1.f + ExtraPush);
	TestEqual(TEXT("Taket holder"), GetPushFactor(1.f, 100.f), 1.f + MaxExtraPush);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoakedHordeTest, "Hordespill.Soaked.VaateFienderGaarSaktere", SoakedTest::Flags)
bool FSoakedHordeTest::RunTest(const FString& Parameters)
{
	using namespace SoakedTest;
	const float Dry = Walk(EHordeKind::Gloamling, EHordeEffect::None, 3.f);
	const float Wet = Walk(EHordeKind::Gloamling, EHordeEffect::Soaked, 3.f);
	TestEqual(TEXT("En vaat fiende gaar saa mye saktere som reglene sier"), Wet / Dry, 1.f - SoakedRules::Slow, 0.05f);
	for (const float Fps : { 30.f, 144.f, 300.f })
	{
		TestEqual(FString::Printf(TEXT("Like langt ved %.0f FPS"), Fps), Walk(EHordeKind::Gloamling, EHordeEffect::Soaked, 5.f, Fps), Walk(EHordeKind::Gloamling, EHordeEffect::Soaked, 5.f), 10.f);
	}
	const float Boss = Walk(EHordeKind::Bellwether, EHordeEffect::Soaked, 3.f) / Walk(EHordeKind::Bellwether, EHordeEffect::None, 3.f);
	TestTrue(TEXT("En boss bremses bare litt"), Boss < 0.95f && Boss > 0.8f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoakedTimeTest, "Hordespill.Soaked.ToerkerOgArvesIkke", SoakedTest::Flags)
bool FSoakedTimeTest::RunTest(const FString& Parameters)
{
	using namespace SoakedTest;
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(-1000.f, 0.f));
	Hit(Sim, EHordeEffect::Soaked);
	TestTrue(TEXT("Vaat etter treffet"), Sim.GetEffects(0).Soak > 0.f && FShownEffects(Sim.GetEffects(0)).bSoaked);
	Sim.AddEnemy(FVector2f(1000.f, 0.f));
	TestEqual(TEXT("En ny fiende er toerr"), Sim.GetEffects(1).Soak, 0.f);
	for (int32 Index = 0; Index < FMath::RoundToInt((SoakedRules::Time + 0.1f) * 60.f); ++Index) { Sim.Step(1.f / 60.f, Player, true); }
	TestEqual(TEXT("Toerr igjen"), Sim.GetEffects(0).Soak, 0.f);
	TestFalse(TEXT("Ingen farge igjen"), FShownEffects(Sim.GetEffects(0)).IsAny());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoakedKnockTest, "Hordespill.Soaked.VaateFienderDyttesLenger", SoakedTest::Flags)
bool FSoakedKnockTest::RunTest(const FString& Parameters)
{
	using namespace SoakedTest;
	const float Dry = PushLength(EHordeEffect::None, EHordeEffect::None);
	TestTrue(TEXT("Dyttet flytter den"), Dry > 0.f);
	TestTrue(TEXT("Vaat dyttes klart lenger"), PushLength(EHordeEffect::Soaked, EHordeEffect::None) > Dry * 1.4f);
	TestEqual(TEXT("Roettene holder ogsaa en vaat fiende"), PushLength(EHordeEffect::Rooted, EHordeEffect::Soaked), 0.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoakedStormTest, "Hordespill.Soaked.StormingFoelgerVarselet", SoakedTest::Flags)
bool FSoakedStormTest::RunTest(const FString& Parameters)
{
	using namespace SoakedTest;
	auto Storm = [](bool bWet, bool bThrough)
	{
		FHordeSim Sim(1);
		Sim.AddEnemy(FVector2f(-1000.f, 0.f));
		if (bWet) { Hit(Sim, EHordeEffect::Soaked); }
		FHordeEnemyState& State = Sim.EditState(0);
		State.bDriven = true;
		State.bThroughPlayer = bThrough;
		State.Drive = FVector2f(800.f, 0.f);
		State.Stun = 0.f;
		for (int32 Index = 0; Index < 60; ++Index) { Sim.Step(1.f / 60.f, Player, true); }
		return Sim.GetPosition(0).X;
	};
	TestEqual(TEXT("Like langt som varselet viser"), Storm(true, true), Storm(false, true), 0.1f);
	TestTrue(TEXT("Vanlig gange bremses"), Storm(true, false) < Storm(false, false) - 100.f);
	return true;
}

#endif
