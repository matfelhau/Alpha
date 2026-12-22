#include "../AbilitySim.h"
#include "../HordeSim.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace AbilityTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f FarAway(2900.f, 2900.f);

	/** Loeper i en bue i Seconds sekunder. Speed 0 staar stille. */
	FVector2f PathAt(float Time, float Speed) { return FVector2f(Speed * Time - 600.f, 200.f * FMath::Sin(Speed > 0.f ? Time * 2.f : 0.f)); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrailRateTest, "Hordespill.Evner.SporetErLiktVedAlleBildefrekvenser", AbilityTest::Flags)
bool FTrailRateTest::RunTest(const FString& Parameters)
{
	using namespace AbilityTest;
	int32 ReferenceHits = 0;
	int32 ReferencePoints = 0;
	for (const int32 Fps : { 300, 30, 60, 144 })
	{
		FHordeSim Horde(1);
		// Lange roetter holder fienden midt i sporet hele tiden.
		Horde.AddEnemy(FVector2f(0.f, 100.f));
		Horde.SetEffectStrength(10.f);
		Horde.ApplyEffect(0, EHordeEffect::Rooted);
		FTrailSim Trail;
		Trail.Begin(PathAt(0.f, 620.f));
		int32 Hits = 0;
		int32 MostPoints = 0;
		for (int32 Frame = 1; Frame <= Fps * 7; ++Frame)
		{
			const float Delta = 1.f / Fps;
			Horde.Step(Delta, FarAway, true);
			Trail.Step(Delta, PathAt(Frame * Delta, 620.f), [&](const FVector2f& Start, const FVector2f& End) { Hits += Horde.HitTrail(Start, End, 75.f, 0.f, 0.5f, EHordeEffect::None); });
			MostPoints = FMath::Max(MostPoints, Trail.GetPoints().Num());
		}
		TestEqual(TEXT("Sporet er borte til slutt"), Trail.GetPoints().Num(), 0);
		if (Fps == 300) { ReferenceHits = Hits; ReferencePoints = MostPoints; }
		TestTrue(FString::Printf(TEXT("Rundt aatte treff paa fire sekunder (%d)"), Hits), Hits >= 8 && Hits <= 9);
		TestTrue(FString::Printf(TEXT("Like mange treff ved %d FPS (%d mot %d)"), Fps, Hits, ReferenceHits), FMath::Abs(Hits - ReferenceHits) <= 1);
		TestTrue(TEXT("Like mange punkter"), FMath::Abs(MostPoints - ReferencePoints) <= 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrailStillTest, "Hordespill.Evner.StillestaaendeSporErEnFlekk", AbilityTest::Flags)
bool FTrailStillTest::RunTest(const FString& Parameters)
{
	using namespace AbilityTest;
	const FTrailSettings Settings;
	FTrailSim Trail;
	const FVector2f Spot(300.f, 0.f);
	Trail.Begin(Spot);
	int32 Strikes = 0;
	bool bSamePlace = true;
	auto Strike = [&](const FVector2f& Start, const FVector2f& End) { ++Strikes; bSamePlace &= Start == Spot && End == Spot; };
	for (int32 Frame = 0; Frame < 60 * 5; ++Frame) { Trail.Step(1.f / 60.f, Spot, Strike); }
	TestTrue(TEXT("Slaar bare der spilleren sto"), bSamePlace);
	TestFalse(TEXT("Leggingen er over"), Trail.IsLaying());
	Strikes = 0;
	Trail.Step(1.f / 60.f, Spot, Strike);
	TestTrue(TEXT("Brenner fortsatt etter fem sekunder"), Strikes > 0);
	for (int32 Frame = 0; Frame < 90; ++Frame) { Trail.Step(1.f / 60.f, Spot, Strike); }
	TestEqual(TEXT("Slukket etter legging og levetid"), Trail.GetPoints().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrailCrossTest, "Hordespill.Evner.KryssGirIkkeDobbelSkade", AbilityTest::Flags)
bool FTrailCrossTest::RunTest(const FString& Parameters)
{
	using namespace AbilityTest;
	const FTrailSettings Settings;
	FHordeSim Horde(1);
	Horde.AddEnemy(FVector2f(0.f, 0.f));
	const float Reach = Settings.Radius + Horde.GetRadius(0);
	auto Hit = [&](const FVector2f& Start, const FVector2f& End) { return Horde.HitTrail(Start, End, Settings.Radius, 4.f, Settings.Interval, EHordeEffect::Burning); };
	TestEqual(TEXT("Akkurat utenfor"), Hit(FVector2f(-100.f, Reach + 1.f), FVector2f(100.f, Reach + 1.f)), 0);
	TestEqual(TEXT("Forbi enden"), Hit(FVector2f(Reach + 1.f, 0.f), FVector2f(Reach + 60.f, 0.f)), 0);
	TestEqual(TEXT("Akkurat innenfor"), Hit(FVector2f(-100.f, Reach - 1.f), FVector2f(100.f, Reach - 1.f)), 1);
	TestEqual(TEXT("Kryssende strekk treffer ikke igjen"), Hit(FVector2f(0.f, -100.f), FVector2f(0.f, 100.f)), 0);
	TestEqual(TEXT("Skade en gang"), Horde.GetState(0).Health, Hordespill::EnemyHealth - 4.f);
	TestEqual(TEXT("Legger paa effekten"), Horde.GetEffects(0).Burn, ElementEffects::BurnTime);
	TestEqual(TEXT("Ingen stans"), Horde.GetState(0).Stun, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBurstBonusTest, "Hordespill.Evner.PulsenDreperFiendenSporetHarMerket", AbilityTest::Flags)
bool FBurstBonusTest::RunTest(const FString& Parameters)
{
	using namespace AbilityTest;
	const FBurstSettings Settings;
	for (const EHordeEffect Effect : { EHordeEffect::Burning, EHordeEffect::Resonance, EHordeEffect::Rooted })
	{
		FHordeSim Horde(1);
		Horde.AddEnemy(FVector2f(200.f, 0.f));
		Horde.AddEnemy(FVector2f(-200.f, 0.f));
		Horde.AddEnemy(FVector2f(0.f, Settings.Radius + 100.f));
		Horde.ApplyEffect(0, Effect);
		const int32 Hits = Horde.HitBurst(FVector2f(0.f, 0.f), Settings.Radius, Settings.Damage, Settings.Bonus, Settings.Knockback, Effect);
		TestEqual(TEXT("To innenfor"), Hits, 2);
		TestFalse(TEXT("Den merkede doer"), Horde.IsAlive(0));
		TestTrue(TEXT("Den friske lever"), Horde.IsAlive(1));
		TestEqual(TEXT("Ett drap"), Horde.GetDeaths().Num(), 1);
		TestTrue(TEXT("Den friske faar effekten"), Horde.HasEffect(1, Effect));
	}
	// Et annet element gir ingen bonus.
	FHordeSim Other(1);
	Other.AddEnemy(FVector2f(200.f, 0.f));
	Other.ApplyEffect(0, EHordeEffect::Burning);
	Other.HitBurst(FVector2f(0.f, 0.f), Settings.Radius, Settings.Damage, Settings.Bonus, Settings.Knockback, EHordeEffect::Rooted);
	TestTrue(TEXT("Ingen bonus paa tvers av elementer"), Other.IsAlive(0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCooldownTest, "Hordespill.Evner.NedkjoelingenStaarStilleIPause", AbilityTest::Flags)
bool FCooldownTest::RunTest(const FString& Parameters)
{
	FAbilityCooldown Cooldown{ 2.f };
	TestTrue(TEXT("Klar fra start"), Cooldown.TryUse());
	TestFalse(TEXT("Ikke to ganger"), Cooldown.TryUse());
	Cooldown.Step(1.f);
	TestEqual(TEXT("Halvveis"), Cooldown.GetFraction(), 0.5f);
	for (int32 Frame = 0; Frame < 100; ++Frame) { Cooldown.Step(0.f); }
	TestEqual(TEXT("Staar stille uten spilltid"), Cooldown.GetFraction(), 0.5f);
	Cooldown.Step(1.f);
	TestTrue(TEXT("Klar igjen"), Cooldown.TryUse());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAbilityDamageSourceTest, "Hordespill.Evner.SkadenTellesPaaRiktigEvne", AbilityTest::Flags)
bool FAbilityDamageSourceTest::RunTest(const FString& Parameters)
{
	const FVector2f Spot(200.f, 0.f);
	FHordeSim Horde(1);
	Horde.AddEnemy(Spot);
	Horde.HitTrail(Spot, Spot, 75.f, 4.f, 0.5f, EHordeEffect::None);
	Horde.HitTrail(Spot, Spot, 75.f, 4.f, 0.5f, EHordeEffect::None);
	Horde.HitBurst(Spot, 100.f, 6.f, 0.f, 0.f, EHordeEffect::None);
	TestEqual(TEXT("Sporet skader en gang per intervall"), static_cast<float>(Horde.GetDamageDone(EHordeDamage::Trail)), 4.f);
	TestEqual(TEXT("Pulsen for seg"), static_cast<float>(Horde.GetDamageDone(EHordeDamage::Burst)), 6.f);
	TestEqual(TEXT("Ingenting paa grunnangrepet"), static_cast<float>(Horde.GetDamageDone(EHordeDamage::Basic)), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTrailFirstHitTest, "Hordespill.Evner.SporetHarFullPauseUansettVentetid", AbilityTest::Flags)
bool FTrailFirstHitTest::RunTest(const FString& Parameters)
{
	using namespace AbilityTest;
	constexpr float Interval = 0.5f;
	const FVector2f Start(-50.f, 0.f);
	const FVector2f End(50.f, 0.f);
	for (const float Fps : { 30.f, 60.f, 300.f })
	{
		// Tiden utenfor sporet foer foerste treff skal ikke korte ned pausen etterpaa, verken for en ny fiende eller en som har vaert truffet foer.
		for (const bool bHitBefore : { false, true })
		{
			for (const float Wait : { 0.f, 0.04f, 0.08f, 0.13f, 1.f })
			{
				FHordeSim Horde(1);
				Horde.AddEnemy(FVector2f(0.f, 0.f));
				Horde.SetEffectStrength(10.f);
				Horde.ApplyEffect(0, EHordeEffect::Rooted);
				auto Run = [&Horde, Fps](float Seconds)
				{
					for (int32 Frame = 0; Frame < FMath::RoundToInt(Seconds * Fps); ++Frame) { Horde.Step(1.f / Fps, FarAway, true); }
				};
				if (bHitBefore)
				{
					Horde.HitTrail(Start, End, 40.f, 1.f, Interval, EHordeEffect::None);
					Run(Interval + 0.1f);
				}
				Run(Wait);
				TestEqual(TEXT("Foerste treff"), Horde.HitTrail(Start, End, 40.f, 1.f, Interval, EHordeEffect::None), 1);
				Run(0.44f);
				TestEqual(FString::Printf(TEXT("Beskyttet etter 0,44 s ved %.0f FPS og %.2f s venting"), Fps, Wait), Horde.HitTrail(Start, End, 40.f, 1.f, Interval, EHordeEffect::None), 0);
				Run(0.1f);
				TestEqual(TEXT("Kan treffes igjen"), Horde.HitTrail(Start, End, 40.f, 1.f, Interval, EHordeEffect::None), 1);
			}
		}
	}
	return true;
}

#endif
