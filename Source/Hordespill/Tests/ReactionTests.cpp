#include "../FlowerSim.h"
#include "../HordeSim.h"
#include "../ReactionRules.h"
#include "../SteamSim.h"
#include "../WildfireSim.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ReactionTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f FarAway(-2900.f, -2900.f);

	/** En rekke blomster med like stor avstand. */
	void PlantRow(FFlowerSim& Flowers, int32 Count, float Apart)
	{
		for (int32 Index = 0; Index < Count; ++Index) { Flowers.Plant(FVector2f(static_cast<float>(Index) * Apart, 0.f)); }
	}

	void Burn(FWildfireSim& Fire, FFlowerSim& Flowers, FHordeSim& Sim, float Seconds, float Fps = 60.f, bool bActive = true)
	{
		for (int32 Index = 0; Index < FMath::RoundToInt(Seconds * Fps); ++Index) { Fire.Step(1.f / Fps, Flowers, Sim, bActive); }
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactionTableTest, "Hordespill.Reaksjoner.TabellenGjelderBeggeVeier", ReactionTest::Flags)
bool FReactionTableTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Burning og Rooted"), ReactionRules::Find(EHordeEffect::Burning, EHordeEffect::Rooted) == EHordeReaction::Wildfire);
	for (const FReactionRow& Row : ReactionRules::GetTable())
	{
		TestTrue(TEXT("To ulike effekter"), Row.First != Row.Second && Row.First != EHordeEffect::None && Row.Second != EHordeEffect::None);
		TestTrue(TEXT("Samme svar begge veier"), ReactionRules::Find(Row.First, Row.Second) == Row.Reaction && ReactionRules::Find(Row.Second, Row.First) == Row.Reaction);
	}
	TestTrue(TEXT("De andre reagerer ikke"), ReactionRules::Find(EHordeEffect::Burning, EHordeEffect::Resonance) == EHordeReaction::None);
	TestTrue(TEXT("Heller ikke med seg selv"), ReactionRules::Find(EHordeEffect::Burning, EHordeEffect::Burning) == EHordeReaction::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSecondEffectTest, "Hordespill.Reaksjoner.ElementNummerToFoelgerBareAngrepene", ReactionTest::Flags)
bool FSecondEffectTest::RunTest(const FString& Parameters)
{
	using namespace ReactionTest;
	auto Hit = [](EHordeEffect Effect, EHordeDamage Source)
	{
		FHordeSim Sim(1);
		Sim.SetSecondEffect(EHordeEffect::Rooted);
		Sim.AddEnemy(FVector2f(0.f, 0.f));
		Sim.HitOne(0, FVector2f(1.f, 0.f), 1.f, 0.f, Effect, Source);
		return Sim.HasEffect(0, EHordeEffect::Rooted);
	};
	for (const EHordeDamage Source : { EHordeDamage::Basic, EHordeDamage::Trail, EHordeDamage::Burst }) { TestTrue(TEXT("Angrep gir begge"), Hit(EHordeEffect::Burning, Source)); }
	TestFalse(TEXT("Brannen i hagen gir ikke roetter"), Hit(EHordeEffect::Burning, EHordeDamage::Effect));
	TestFalse(TEXT("Skade uten element gir ingenting"), Hit(EHordeEffect::None, EHordeDamage::Basic));

	FHordeSim Sim(1);
	Sim.SetSecondEffect(EHordeEffect::Rooted);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	Sim.HitOne(0, FVector2f(1.f, 0.f), 1.f, 0.f, EHordeEffect::Burning, EHordeDamage::Basic);
	TestTrue(TEXT("Reaksjonen meldes"), Sim.GetReactions().Num() == 1 && Sim.GetReactions()[0].Reaction == EHordeReaction::Wildfire);
	Sim.HitOne(0, FVector2f(1.f, 0.f), 1.f, 0.f, EHordeEffect::Burning, EHordeDamage::Basic);
	TestEqual(TEXT("Men ikke for hvert treff"), Sim.GetReactions().Num(), 1);
	Sim.HitOne(0, FVector2f(1.f, 0.f), 1000.f, 0.f, EHordeEffect::Burning, EHordeDamage::Basic);
	TestTrue(TEXT("Bloom som nummer to gir ogsaa blomster"), Sim.GetDeaths().Num() == 1 && Sim.GetDeaths()[0].bFlower);

	FHordeSim One(1);
	One.AddEnemy(FVector2f(0.f, 0.f));
	One.HitOne(0, FVector2f(1.f, 0.f), 1.f, 0.f, EHordeEffect::Burning, EHordeDamage::Basic);
	TestEqual(TEXT("Ett element reagerer ikke"), One.GetReactions().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWildfireSpreadTest, "Hordespill.Reaksjoner.HagenBrennerOppOgBrannenSlukner", ReactionTest::Flags)
bool FWildfireSpreadTest::RunTest(const FString& Parameters)
{
	using namespace ReactionTest;
	for (const float Fps : { 30.f, 60.f, 144.f })
	{
		FHordeSim Sim(1);
		FFlowerSim Flowers;
		FWildfireSim Fire;
		PlantRow(Flowers, 8, 120.f);
		// Staar for langt unna til at brannen naar fram.
		Flowers.Plant(FVector2f(1500.f, 0.f));
		TestEqual(TEXT("Bare de naermeste tar fyr"), Fire.Ignite(FVector2f(0.f, 0.f), 100.f, Flowers), 1);
		TestEqual(TEXT("Den samme tennes ikke to ganger"), Fire.Ignite(FVector2f(0.f, 0.f), 100.f, Flowers), 0);
		Burn(Fire, Flowers, Sim, 1.f, Fps);
		TestEqual(FString::Printf(TEXT("Spredt to ledd paa ett sekund ved %.0f FPS"), Fps), Fire.GetBurning().Num(), 3);
		Burn(Fire, Flowers, Sim, 8.f, Fps);
		TestEqual(TEXT("Brannen slukner"), Fire.GetBurning().Num(), 0);
		TestEqual(TEXT("Bare den som sto alene, er igjen"), Flowers.GetStandingCount(), 1);
	}
	FHordeSim Sim(1);
	FFlowerSim Flowers;
	FWildfireSim Fire;
	PlantRow(Flowers, FFlowerSim::MaxStanding, 60.f);
	Fire.Ignite(FVector2f(0.f, 0.f), 100000.f, Flowers);
	TestEqual(TEXT("Taket holder"), Fire.GetBurning().Num(), FWildfireSim::MaxBurning);
	// En evne plukker blomsten mens den brenner.
	const int32 Id = Fire.GetBurning()[0].Id;
	TestTrue(TEXT("Plukkes"), Flowers.Pick(Id));
	Burn(Fire, Flowers, Sim, WildfireRules::BurnTime + 0.1f);
	TestFalse(TEXT("Og er borte"), Flowers.Pick(Id));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWildfireHurtTest, "Hordespill.Reaksjoner.BrannenSkaderEnGangPerSlag", ReactionTest::Flags)
bool FWildfireHurtTest::RunTest(const FString& Parameters)
{
	using namespace ReactionTest;
	auto Damage = [](int32 NumFlowers, bool bActive)
	{
		FHordeSim Sim(1);
		FFlowerSim Flowers;
		FWildfireSim Fire;
		Sim.AddEnemy(FVector2f(0.f, 0.f));
		Sim.AddEnemy(FVector2f(1000.f, 0.f));
		for (int32 Index = 0; Index < NumFlowers; ++Index) { Flowers.Plant(FVector2f(0.f, 0.f)); }
		Fire.Ignite(FVector2f(0.f, 0.f), 300.f, Flowers);
		// Kortere enn to slag. Horden staar stille, saa Burning teller ikke med.
		Burn(Fire, Flowers, Sim, 0.4f, 60.f, bActive);
		return Hordespill::EnemyHealth - Sim.GetState(0).Health + 100.f * (Hordespill::EnemyHealth - Sim.GetState(1).Health);
	};
	TestEqual(TEXT("En blomst"), Damage(1, true), WildfireRules::Damage, 0.001f);
	TestEqual(TEXT("Fem blomster gir ikke mer"), Damage(5, true), WildfireRules::Damage, 0.001f);
	TestEqual(TEXT("Runden er over: ingen skade"), Damage(5, false), 0.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSteamTest, "Hordespill.Reaksjoner.DampenSkaderDemRundt", ReactionTest::Flags)
bool FSteamTest::RunTest(const FString& Parameters)
{
	using namespace ReactionTest;
	TestTrue(TEXT("Burning og Soaked"), ReactionRules::Find(EHordeEffect::Soaked, EHordeEffect::Burning) == EHordeReaction::Steam);
	FHordeSim Wet(1);
	Wet.AddEnemy(FVector2f(0.f, 0.f));
	Wet.HitOne(0, FVector2f(1.f, 0.f), 1.f, 0.f, EHordeEffect::Soaked, EHordeDamage::Basic);
	Wet.HitOne(0, FVector2f(1.f, 0.f), 1.f, 0.f, EHordeEffect::Burning, EHordeDamage::Basic);
	TestTrue(TEXT("Meldes"), Wet.GetReactions().Num() == 1 && Wet.GetReactions()[0].Reaction == EHordeReaction::Steam);

	auto Damage = [this](int32 Clouds, float Seconds, float Fps, bool bActive, float Strength)
	{
		FHordeSim Sim(1);
		Sim.SetReactionStrength(EHordeReaction::Steam, Strength);
		FSteamSim Steam;
		Sim.AddEnemy(FVector2f(100.f, 0.f));
		Sim.AddEnemy(FVector2f(1000.f, 0.f));
		for (int32 Index = 0; Index < Clouds; ++Index) { Steam.Add(FVector2f(0.f, 120.f * Index)); }
		for (int32 Step = 0; Step < FMath::RoundToInt(Seconds * Fps); ++Step) { Steam.Step(1.f / Fps, Sim, bActive); }
		TestEqual(TEXT("Den langt unna gaar fri"), Sim.GetState(1).Health, Hordespill::EnemyHealth, 0.001f);
		TestEqual(TEXT("Dampen lager ikke mer damp"), Sim.GetReactions().Num(), 0);
		return Hordespill::EnemyHealth - Sim.GetState(0).Health;
	};
	TestEqual(TEXT("Ett slag"), Damage(1, 0.4f, 60.f, true, 1.f), SteamRules::Damage, 0.001f);
	TestEqual(TEXT("To skyer gir ikke mer"), Damage(2, 0.4f, 60.f, true, 1.f), SteamRules::Damage, 0.001f);
	TestEqual(TEXT("Styrken gjelder"), Damage(1, 0.4f, 60.f, true, 2.f), 2.f * SteamRules::Damage, 0.001f);
	TestEqual(TEXT("Runden er over: ingen skade"), Damage(1, 0.4f, 60.f, false, 1.f), 0.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSteamRateTest, "Hordespill.Reaksjoner.DampenSkaderLiktVedAlleBildefrekvenser", ReactionTest::Flags)
bool FSteamRateTest::RunTest(const FString& Parameters)
{
	// Skyen friskes opp etter Refresh sekunder, eller aldri.
	auto Lost = [](float Seconds, int32 Fps, float Refresh)
	{
		FHordeSim Sim;
		Sim.AddEnemy(FVector2f(0.f, 0.f));
		// Svak nok til at fienden staar hele tiden.
		Sim.SetReactionStrength(EHordeReaction::Steam, 0.2f);
		FSteamSim Steam;
		Steam.Add(FVector2f(0.f, 0.f));
		const int32 Again = Refresh > 0.f ? FMath::RoundToInt(Refresh * Fps) : -1;
		for (int32 Step = 0; Step < FMath::RoundToInt(Seconds * Fps); ++Step)
		{
			if (Step == Again) { Steam.Add(FVector2f(0.f, 0.f)); }
			Steam.Step(1.f / Fps, Sim, true);
		}
		return Hordespill::EnemyHealth - Sim.GetState(0).Health;
	};
	for (const int32 Fps : { 30, 60, 120, 144 })
	{
		TestEqual(TEXT("Fire slag paa 1,6 sekunder"), Lost(1.6f, Fps, 0.f), 4.f * 0.2f * SteamRules::Damage, 0.001f);
		TestEqual(TEXT("Fem i hele levetiden"), Lost(4.f, Fps, 0.f), 5.f * 0.2f * SteamRules::Damage, 0.001f);
		TestEqual(TEXT("To til naar den friskes opp etter ett sekund"), Lost(5.f, Fps, 1.f), 7.f * 0.2f * SteamRules::Damage, 0.001f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSteamReachTest, "Hordespill.Reaksjoner.StoerreDampskyerNaarLenger", ReactionTest::Flags)
bool FSteamReachTest::RunTest(const FString& Parameters)
{
	auto Damage = [](float Reach)
	{
		FHordeSim Sim(1);
		FSteamSim Steam;
		Steam.SetReach(Reach);
		// Godt utenfor en vanlig sky, ogsaa naar kroppen til fienden regnes med.
		Sim.AddEnemy(FVector2f(1.6f * SteamRules::Radius, 0.f));
		Steam.Add(FVector2f(0.f, 0.f));
		for (int32 Step = 0; Step < 20; ++Step) { Steam.Step(1.f / 60.f, Sim, true); }
		return Hordespill::EnemyHealth - Sim.GetState(0).Health;
	};
	TestEqual(TEXT("En vanlig sky naar ikke fram"), Damage(1.f), 0.f, 0.001f);
	TestEqual(TEXT("En stoerre gjoer, med samme skade"), Damage(1.6f), SteamRules::Damage, 0.001f);
	FSteamSim Steam;
	Steam.SetReach(1.5f);
	Steam.Reset();
	TestEqual(TEXT("Ny runde har vanlig stoerrelse"), Steam.GetRadius(), SteamRules::Radius);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSteamCloudTest, "Hordespill.Reaksjoner.DampskyeneSamlesOgForsvinner", ReactionTest::Flags)
bool FSteamCloudTest::RunTest(const FString& Parameters)
{
	FHordeSim Sim(1);
	FSteamSim Steam;
	Steam.Add(FVector2f(0.f, 0.f));
	for (int32 Step = 0; Step < 120; ++Step) { Steam.Step(1.f / 60.f, Sim, true); }
	Steam.Add(FVector2f(50.f, 0.f));
	TestEqual(TEXT("Naer en sky blir det ingen ny"), Steam.GetClouds().Num(), 1);
	TestEqual(TEXT("Men den varer lenger"), Steam.GetClouds()[0].Left, SteamRules::Life, 0.001f);
	for (int32 Index = 0; Index < 200; ++Index) { Steam.Add(FVector2f(300.f * (Index % 15), 300.f * (Index / 15))); }
	TestEqual(TEXT("Taket holder"), Steam.GetClouds().Num(), FSteamSim::MaxClouds);
	for (int32 Step = 0; Step < 160; ++Step) { Steam.Step(1.f / 60.f, Sim, true); }
	TestEqual(TEXT("Alle blir borte"), Steam.GetClouds().Num(), 0);
	Steam.Add(FVector2f(0.f, 0.f));
	Steam.Reset();
	TestEqual(TEXT("Ny runde"), Steam.GetClouds().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReactionStrengthTest, "Hordespill.Reaksjoner.StyrkenGjelderHverReaksjonOgNullstilles", ReactionTest::Flags)
bool FReactionStrengthTest::RunTest(const FString& Parameters)
{
	using namespace ReactionTest;
	auto Damage = [](float Strength, float Effects)
	{
		FHordeSim Sim(1);
		FFlowerSim Flowers;
		FWildfireSim Fire;
		Sim.SetReactionStrength(EHordeReaction::Wildfire, Strength);
		Sim.SetEffectStrength(Effects);
		Sim.AddEnemy(FVector2f(0.f, 0.f));
		Flowers.Plant(FVector2f(0.f, 0.f));
		Fire.Ignite(FVector2f(0.f, 0.f), 300.f, Flowers);
		Burn(Fire, Flowers, Sim, 0.4f);
		return Hordespill::EnemyHealth - Sim.GetState(0).Health;
	};
	TestEqual(TEXT("Sterkere brann"), Damage(1.5f, 1.f), 1.5f * WildfireRules::Damage, 0.001f);
	TestEqual(TEXT("Oppaa styrken til effektene"), Damage(1.5f, 1.2f), 1.8f * WildfireRules::Damage, 0.001f);
	TestEqual(TEXT("Aldri under null"), Damage(-1.f, 1.f), 0.f, 0.001f);
	FHordeSim Sim(1);
	TestEqual(TEXT("Vanlig er 1"), Sim.GetReactionStrength(EHordeReaction::Wildfire), 1.f);
	Sim.SetReactionStrength(EHordeReaction::Wildfire, 2.f);
	Sim.Reset(2);
	TestEqual(TEXT("Ny runde har vanlig styrke"), Sim.GetReactionStrength(EHordeReaction::Wildfire), 1.f);
	return true;
}

#endif
