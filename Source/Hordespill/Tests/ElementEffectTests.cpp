#include "../FlowerSim.h"
#include "../HordeSim.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ElementTest
{
	using namespace ElementEffects;
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f FarAway(-2900.f, -2900.f);
	constexpr float Frame = 1.f / 60.f;

	void Run(FHordeSim& Sim, float Seconds, float Fps = 60.f, bool bChase = true)
	{
		const int32 Frames = FMath::RoundToInt(Seconds * Fps);
		for (int32 Index = 0; Index < Frames; ++Index) { Sim.Step(1.f / Fps, FarAway, bChase); }
	}

	void HitAt(FHordeSim& Sim, const FVector2f& Point, float Damage, EHordeEffect Effect, float Knockback = 0.f)
	{
		Sim.HitAlongSegment(Point, Point, 1.f, Damage, Knockback, Effect);
	}

	/** Treffer den foerste fienden der den staar naa. */
	void HitFirst(FHordeSim& Sim, float Damage, EHordeEffect Effect, float Knockback = 0.f) { HitAt(Sim, Sim.GetPosition(0), Damage, Effect, Knockback); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBurnDamageTest, "Hordespill.Effekter.BrannGirLikSkadeVedAlleBildefrekvenser", ElementTest::Flags)
bool FBurnDamageTest::RunTest(const FString& Parameters)
{
	using namespace ElementTest;
	for (const float Fps : { 30.f, 60.f, 120.f, 300.f, 500.f })
	{
		FHordeSim Sim(1);
		Sim.AddEnemy(FVector2f(0.f, 0.f));
		HitFirst(Sim, 1.f, EHordeEffect::Burning);
		Run(Sim, 1.f, Fps);
		TestEqual(FString::Printf(TEXT("Skade etter ett sekund ved %.0f FPS"), Fps), Sim.GetState(0).Health, Hordespill::EnemyHealth - 1.f - BurnPerSecond, 0.02f);
		Run(Sim, BurnTime, Fps);
		TestEqual(FString::Printf(TEXT("Samlet skade ved %.0f FPS"), Fps), Sim.GetState(0).Health, Hordespill::EnemyHealth - 1.f - BurnPerSecond * BurnTime, 0.02f);
		TestEqual(TEXT("Brannen slukner"), Sim.GetEffects(0).Burn, 0.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBurnKillTest, "Hordespill.Effekter.BrannDreperOgTellerSomDrap", ElementTest::Flags)
bool FBurnKillTest::RunTest(const FString& Parameters)
{
	using namespace ElementTest;
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	Sim.AddEnemy(FVector2f(1000.f, 0.f));
	HitFirst(Sim, Hordespill::FireballDamage, EHordeEffect::Burning);
	TestEqual(TEXT("Lever etter treffet"), Sim.GetAliveCount(), 2);
	Run(Sim, BurnTime);
	TestEqual(TEXT("En ildkule og brannen er nok"), Sim.GetKillCount(), 1);
	TestEqual(TEXT("Ett drap aa gi EXP for"), Sim.GetDeaths().Num(), 1);
	TestFalse(TEXT("Brann gir ikke blomst"), Sim.GetDeaths()[0].bFlower);
	TestEqual(TEXT("Den andre lever"), Sim.GetAliveCount(), 1);
	TestEqual(TEXT("Den andre arver ikke noe"), Sim.GetState(0).Health, Hordespill::EnemyHealth);

	// Runden er over: ingen flere drap.
	FHordeSim Over(1);
	Over.AddEnemy(FVector2f(0.f, 0.f));
	HitFirst(Over, Hordespill::FireballDamage, EHordeEffect::Burning);
	Run(Over, 5.f, 60.f, false);
	TestEqual(TEXT("Ingen drap etter at runden er over"), Over.GetKillCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBurnRefreshTest, "Hordespill.Effekter.NyttTreffForlengerBrannen", ElementTest::Flags)
bool FBurnRefreshTest::RunTest(const FString& Parameters)
{
	using namespace ElementTest;
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	HitFirst(Sim, 0.f, EHordeEffect::Burning);
	HitFirst(Sim, 0.f, EHordeEffect::Burning);
	Run(Sim, 1.f);
	TestEqual(TEXT("To treff brenner ikke fortere"), Sim.GetState(0).Health, Hordespill::EnemyHealth - BurnPerSecond, 0.02f);
	HitFirst(Sim, 0.f, EHordeEffect::Burning);
	TestEqual(TEXT("Full tid igjen"), Sim.GetEffects(0).Burn, BurnTime);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FResonanceTest, "Hordespill.Effekter.FemteLydtreffGirSjokkboelge", ElementTest::Flags)
bool FResonanceTest::RunTest(const FString& Parameters)
{
	using namespace ElementTest;
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	Sim.AddEnemy(FVector2f(200.f, 0.f));
	Sim.AddEnemy(FVector2f(WaveRadius + 200.f, 0.f));
	for (int32 Hit = 1; Hit < MaxCharges; ++Hit)
	{
		HitFirst(Sim, 1.f, EHordeEffect::Resonance);
		TestEqual(TEXT("Ladningene teller treffene"), Sim.GetEffects(0).Charges, Hit);
	}
	Sim.Step(0.001f, FarAway, true);
	TestEqual(TEXT("Ingen boelge foer det femte"), Sim.GetWaves().Num(), 0);
	HitFirst(Sim, 1.f, EHordeEffect::Resonance);
	Sim.Step(0.001f, FarAway, true);
	TestEqual(TEXT("En boelge"), Sim.GetWaves().Num(), 1);
	TestEqual(TEXT("Full styrke"), Sim.GetWaves()[0].Strength, 1.f);
	TestEqual(TEXT("Den som ladet, tar bare treffene"), Sim.GetState(0).Health, Hordespill::EnemyHealth - MaxCharges);
	TestEqual(TEXT("Naboen tar skade"), Sim.GetState(1).Health, Hordespill::EnemyHealth - WaveDamage);
	TestEqual(TEXT("Utenfor rekkevidde"), Sim.GetState(2).Health, Hordespill::EnemyHealth);
	TestEqual(TEXT("Boelgen lader ingen"), Sim.GetEffects(1).Charges, 0);
	TestEqual(TEXT("Ladningen er brukt"), Sim.GetEffects(0).Charges, 0);

	HitFirst(Sim, 1.f, EHordeEffect::Resonance);
	Run(Sim, ChargeTime + 0.1f);
	TestEqual(TEXT("Ladningen toner ut"), Sim.GetEffects(0).Charges, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FResonanceEarlyTest, "Hordespill.Effekter.TidligLyddrapGirSvakereBoelge", ElementTest::Flags)
bool FResonanceEarlyTest::RunTest(const FString& Parameters)
{
	using namespace ElementTest;
	float Before = 0.f;
	for (int32 Hits = 1; Hits <= MaxCharges; ++Hits)
	{
		FHordeSim Sim(1);
		Sim.AddEnemy(FVector2f(0.f, 0.f));
		Sim.AddEnemy(FVector2f(120.f, 0.f));
		for (int32 Hit = 0; Hit < Hits; ++Hit) { HitFirst(Sim, Hordespill::EnemyHealth / Hits + 0.01f, EHordeEffect::Resonance); }
		TestEqual(TEXT("Drept"), Sim.GetKillCount(), 1);
		Sim.Step(0.001f, FarAway, true);
		if (!TestEqual(TEXT("Alltid noeyaktig en boelge"), Sim.GetWaves().Num(), 1)) { return false; }
		TestEqual(TEXT("Styrken foelger ladningene"), Sim.GetWaves()[0].Strength, static_cast<float>(Hits) / MaxCharges);
		const float Lost = Hordespill::EnemyHealth - Sim.GetState(0).Health;
		TestTrue(TEXT("Flere ladninger gir mer skade"), Lost > Before);
		Before = Lost;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FResonanceChainTest, "Hordespill.Effekter.BoelgerStarterIkkeNyeOgStablesIkke", ElementTest::Flags)
bool FResonanceChainTest::RunTest(const FString& Parameters)
{
	using namespace ElementTest;
	// Ti ladede fiender tett sammen faar det femte treffet samtidig, ved siden av en uten ladning.
	FHordeSim Sim(1);
	for (int32 Index = 0; Index < 10; ++Index) { Sim.AddEnemy(FVector2f(Index * 20.f, 0.f)); }
	Sim.AddEnemy(FVector2f(0.f, 200.f));
	for (int32 Hit = 0; Hit < MaxCharges; ++Hit)
	{
		TBitArray<> Struck(false, FHordeSim::MaxSlots);
		Sim.HitInCircle(FVector2f(90.f, 0.f), 100.f, 0.f, 0.f, EHordeEffect::Resonance, Struck, [](const FHordeSimHit&) {});
	}
	Sim.Step(0.001f, FarAway, true);
	TestEqual(TEXT("Ti boelger"), Sim.GetWaves().Num(), 10);
	TestEqual(TEXT("Naboen tar skade fra en"), Sim.GetState(10).Health, Hordespill::EnemyHealth - WaveDamage);

	// Alle er nesten doede og ladet. En boelge dreper dem uten at noen av dem sender ut sin egen.
	FHordeSim Chain(1);
	for (int32 Index = 0; Index < 20; ++Index) { Chain.AddEnemy(FVector2f(Index * 100.f, 0.f)); }
	for (int32 Index = 0; Index < 20; ++Index) { HitAt(Chain, Chain.GetPosition(Index), Hordespill::EnemyHealth - 1.f, EHordeEffect::Resonance); }
	HitFirst(Chain, 5.f, EHordeEffect::Resonance);
	Run(Chain, 1.f);
	TestEqual(TEXT("Bare den ene boelgen"), Chain.GetWaves().Num(), 1);
	TestTrue(TEXT("Den drepte noen"), Chain.GetKillCount() > 1);
	TestTrue(TEXT("Den spredte seg ikke til alle"), Chain.GetAliveCount() > 10);
	TestEqual(TEXT("Alle drap teller"), Chain.GetDeaths().Num(), Chain.GetKillCount());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRootHoldTest, "Hordespill.Effekter.RoetterHolderFastOgSlipper", ElementTest::Flags)
bool FRootHoldTest::RunTest(const FString& Parameters)
{
	using namespace ElementTest;
	for (const float Fps : { 30.f, 60.f, 120.f, 300.f })
	{
		FHordeSim Sim(1);
		Sim.AddEnemy(FVector2f(0.f, 0.f));
		Run(Sim, 0.5f, Fps);
		const FVector2f Held = Sim.GetPosition(0);
		HitFirst(Sim, 1.f, EHordeEffect::Rooted, 800.f);
		Run(Sim, RootTime - 0.1f, Fps);
		TestTrue(FString::Printf(TEXT("Staar stille ved %.0f FPS, ogsaa mot dytt"), Fps), Sim.GetPosition(0) == Held);
		Run(Sim, 0.5f, Fps);
		TestTrue(TEXT("Gaar videre etterpaa"), (Sim.GetPosition(0) - Held).Size() > 40.f);

		// Kan ikke laases fast hele tiden.
		HitFirst(Sim, 1.f, EHordeEffect::Rooted);
		TestEqual(TEXT("Pause foer neste gang"), Sim.GetEffects(0).Root, 0.f);
		Run(Sim, RootGuard, Fps);
		HitFirst(Sim, 1.f, EHordeEffect::Rooted);
		TestEqual(TEXT("Kan holdes igjen"), Sim.GetEffects(0).Root, RootTime);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRootFlowerTest, "Hordespill.Effekter.BloomDrapBlirBlomst", ElementTest::Flags)
bool FRootFlowerTest::RunTest(const FString& Parameters)
{
	using namespace ElementTest;
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	Sim.AddEnemy(FVector2f(500.f, 0.f));
	Sim.AddEnemy(FVector2f(1000.f, 0.f));
	HitAt(Sim, FVector2f(0.f, 0.f), 100.f, EHordeEffect::Rooted);
	HitAt(Sim, FVector2f(500.f, 0.f), 1.f, EHordeEffect::Rooted);
	HitAt(Sim, FVector2f(500.f, 0.f), 100.f, EHordeEffect::None);
	HitAt(Sim, FVector2f(1000.f, 0.f), 100.f, EHordeEffect::None);
	if (!TestEqual(TEXT("Tre drap"), Sim.GetDeaths().Num(), 3)) { return false; }
	TestTrue(TEXT("Drept av Bloom"), Sim.GetDeaths()[0].bFlower);
	TestTrue(TEXT("Drept av noe annet mens den ble holdt fast"), Sim.GetDeaths()[1].bFlower);
	TestFalse(TEXT("Vanlig drap"), Sim.GetDeaths()[2].bFlower);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEffectMixTest, "Hordespill.Effekter.FlereEffekterPaaSammeFiende", ElementTest::Flags)
bool FEffectMixTest::RunTest(const FString& Parameters)
{
	using namespace ElementTest;
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	HitFirst(Sim, 0.f, EHordeEffect::Burning);
	HitFirst(Sim, 0.f, EHordeEffect::Resonance);
	HitFirst(Sim, 0.f, EHordeEffect::Rooted);
	Run(Sim, 1.f);
	TestTrue(TEXT("Alle tre ligger der"), Sim.GetEffects(0).Burn > 0.f && Sim.GetEffects(0).Charges == 1 && Sim.GetEffects(0).Root > 0.f);
	TestEqual(TEXT("Brannen virker som vanlig"), Sim.GetState(0).Health, Hordespill::EnemyHealth - BurnPerSecond, 0.02f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEffectStrengthTest, "Hordespill.Effekter.StyrkenGjelderAlleTreOgNullstilles", ElementTest::Flags)
bool FEffectStrengthTest::RunTest(const FString& Parameters)
{
	using namespace ElementTest;
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	Sim.AddEnemy(FVector2f(150.f, 0.f));
	Sim.SetEffectStrength(1.5f);
	HitFirst(Sim, 0.f, EHordeEffect::Rooted);
	TestEqual(TEXT("Holder lenger"), Sim.GetEffects(0).Root, RootTime * 1.5f);
	for (int32 Hit = 0; Hit < MaxCharges; ++Hit) { HitFirst(Sim, 0.f, EHordeEffect::Resonance); }
	Sim.Step(0.001f, FarAway, true);
	TestEqual(TEXT("Sterkere boelge"), Sim.GetState(1).Health, Hordespill::EnemyHealth - WaveDamage * 1.5f, 0.01f);
	HitFirst(Sim, 0.f, EHordeEffect::Burning);
	Run(Sim, 1.f);
	TestEqual(TEXT("Sterkere brann"), Sim.GetState(0).Health, Hordespill::EnemyHealth - BurnPerSecond * 1.5f, 0.03f);
	Sim.Reset(1);
	TestEqual(TEXT("Ny runde har vanlig styrke"), Sim.GetEffectStrength(), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEffectReuseTest, "Hordespill.Effekter.NyeFienderArverIngenting", ElementTest::Flags)
bool FEffectReuseTest::RunTest(const FString& Parameters)
{
	using namespace ElementTest;
	FHordeSim Sim(1);
	for (int32 Index = 0; Index < 50; ++Index) { Sim.AddEnemy(FVector2f(Index * 110.f - 2700.f, 1000.f)); }
	// Merk hver tredje, og drep hver femte.
	TArray<int32> BurningSlots;
	for (int32 Index = 0; Index < 50; Index += 3) { Sim.ApplyEffect(Index, EHordeEffect::Burning); }
	for (int32 Index = 0; Index < 50; Index += 5) { HitAt(Sim, Sim.GetPosition(Index), 100.f, EHordeEffect::None); }
	for (int32 Index = 0; Index < 50; ++Index)
	{
		if (Sim.IsAlive(Index) && Sim.GetEffects(Index).Burn > 0.f) { BurningSlots.Add(Sim.GetState(Index).Slot); }
	}
	Run(Sim, 0.5f);
	for (int32 Index = 0; Index < 10; ++Index) { Sim.AddEnemy(FVector2f(Index * 110.f, -1000.f)); }
	int32 Burning = 0;
	bool bSame = true;
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		if (Sim.GetEffects(Index).Burn <= 0.f) { continue; }
		++Burning;
		bool bFound = false;
		for (const int32 Slot : BurningSlots) { bFound |= Slot == Sim.GetState(Index).Slot; }
		bSame &= bFound;
	}
	TestEqual(TEXT("Like mange brenner"), Burning, BurningSlots.Num());
	TestTrue(TEXT("Det er de samme fiendene"), bSame);

	Sim.Reset(1);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	TestTrue(TEXT("Ny runde er uten effekter"), Sim.GetEffects(0).Burn == 0.f && Sim.GetDeaths().Num() == 0 && Sim.GetWaves().Num() == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEffectCrowdTest, "Hordespill.Effekter.TaalerFullHorde", ElementTest::Flags)
bool FEffectCrowdTest::RunTest(const FString& Parameters)
{
	using namespace ElementTest;
	FHordeSim Sim(4);
	const FVector2f Player(0.f, 0.f);
	constexpr int32 Count = 1500;
	int64 Deaths = 0;
	bool bValid = true;
	for (int32 Index = 0; Index < 300; ++Index)
	{
		Sim.SetPopulation(Count, Player);
		// Alle tre effektene treffer et stort omraade omtrent ti ganger i sekundet.
		if (Index % 6 == 0)
		{
			for (const EHordeEffect Effect : { EHordeEffect::Burning, EHordeEffect::Resonance, EHordeEffect::Rooted })
			{
				TBitArray<> Struck(false, FHordeSim::MaxSlots);
				Sim.HitInCircle(Player, 1500.f, 1.f, 100.f, Effect, Struck, [](const FHordeSimHit&) {});
			}
		}
		Sim.Step(Frame, Player, true);
		Deaths += Sim.GetDeaths().Num();
		Sim.ClearDeaths();
		Sim.ClearWaves();
		for (int32 Enemy = 0; Enemy < Sim.Num(); ++Enemy)
		{
			const FVector2f Position = Sim.GetPosition(Enemy);
			bValid &= Sim.IsAlive(Enemy) && FMath::Abs(Position.X) <= Hordespill::ArenaHalfSize && FMath::Abs(Position.Y) <= Hordespill::ArenaHalfSize;
		}
	}
	TestTrue(TEXT("Alle er levende og inne i arenaen etter hvert steg"), bValid);
	TestTrue(TEXT("Mange doede"), Deaths > 1000);
	TestEqual(TEXT("Hvert drap er meldt en gang"), Deaths, static_cast<int64>(Sim.GetKillCount()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFlowerCapTest, "Hordespill.Effekter.EldsteBlomstVisnerFoerst", ElementTest::Flags)
bool FFlowerCapTest::RunTest(const FString& Parameters)
{
	FFlowerSim Garden;
	for (int32 Index = 0; Index < FFlowerSim::MaxStanding; ++Index) { Garden.Plant(FVector2f(Index * 60.f, 0.f)); }
	Garden.Step(1.f);
	TestFalse(TEXT("Alle staar"), Garden.GetFlowers()[0].IsWilting());
	Garden.Plant(FVector2f(-500.f, 0.f));
	TestTrue(TEXT("Den eldste visner"), Garden.GetFlowers()[0].IsWilting());
	TestFalse(TEXT("Den nest eldste staar"), Garden.GetFlowers()[1].IsWilting());
	TestEqual(TEXT("Taket holdes"), Garden.GetStandingCount(), FFlowerSim::MaxStanding);
	Garden.Step(FFlowerSim::WiltTime);
	TestEqual(TEXT("Den eldste er borte"), Garden.GetFlowers()[0].Position.X, 60.f);
	TestEqual(TEXT("Den nyeste er sist"), Garden.GetFlowers()[Garden.GetFlowers().Num() - 1].Position.X, -500.f);

	for (int32 Index = 0; Index < 2000; ++Index) { Garden.Plant(FVector2f(0.f, 0.f)); }
	TestTrue(TEXT("Aldri flere enn det er plass til aa tegne"), Garden.GetFlowers().Num() <= FFlowerSim::MaxFlowers);
	TestEqual(TEXT("Taket holdes ogsaa ved mange drap"), Garden.GetStandingCount(), FFlowerSim::MaxStanding);
	Garden.Reset();
	TestEqual(TEXT("Ny runde er tom"), Garden.GetFlowers().Num(), 0);

	for (int32 Index = 0; Index < 6; ++Index) { Garden.Plant(FVector2f(100.f, 100.f)); }
	float Closest = 1000.f;
	for (int32 A = 0; A < 6; ++A)
	{
		for (int32 B = 0; B < A; ++B) { Closest = FMath::Min(Closest, (Garden.GetFlowers()[A].Position - Garden.GetFlowers()[B].Position).Size()); }
	}
	TestTrue(FString::Printf(TEXT("Drap paa samme sted brer seg utover (%.0f cm)"), Closest), Closest >= FFlowerSim::Spacing - 0.1f);
	return true;
}

#endif
