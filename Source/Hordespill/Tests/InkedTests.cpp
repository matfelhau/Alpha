#include "../Fiender/EnemyKinds.h"
#include "../Fiender/EnemyShotSim.h"
#include "../Fiender/MonsterSim.h"
#include "../HordeSim.h"
#include "../InkedRules.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace InkedTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Player(0.f, 2500.f);

	/** Count fiender langt fra hverandre, alle merket. */
	void Fill(FHordeSim& Sim, int32 Count, bool bInked = true)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Sim.AddEnemy(FVector2f(-1500.f + 300.f * static_cast<float>(Index), -1500.f));
			if (bInked) { Sim.ApplyEffect(Index, EHordeEffect::Inked); }
		}
	}

	void Hit(FHordeSim& Sim, int32 Index, float Damage, EHordeDamage Source = EHordeDamage::Basic)
	{
		Sim.HitOne(Index, FVector2f(1.f, 0.f), Damage, 0.f, EHordeEffect::None, Source);
	}

	void Run(FHordeSim& Sim, float Seconds, float Fps = 60.f, bool bChase = true)
	{
		const int32 Frames = FMath::RoundToInt(Seconds * Fps);
		for (int32 Index = 0; Index < Frames; ++Index) { Sim.Step(1.f / Fps, Player, bChase); }
	}

	float Lost(const FHordeSim& Sim, int32 Index) { return Sim.GetState(Index).MaxHealth - Sim.GetState(Index).Health; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInkedShareTest, "Hordespill.Inked.DelerSkadeMedDeAndre", InkedTest::Flags)
bool FInkedShareTest::RunTest(const FString& Parameters)
{
	using namespace InkedTest;
	FHordeSim Sim(1);
	Fill(Sim, 3);
	Sim.AddEnemy(FVector2f(1500.f, -1500.f));
	Hit(Sim, 0, 10.f);
	TestEqual(TEXT("Ikke foer summen deles ut"), Lost(Sim, 1), 0.f);
	Run(Sim, 1.f);
	TestEqual(TEXT("Den som ble truffet, faar ikke sin egen skade tilbake"), Lost(Sim, 0), 10.f, 0.001f);
	TestEqual(TEXT("De andre tar en del"), Lost(Sim, 1), 10.f * InkedRules::Share, 0.001f);
	TestEqual(TEXT("Uansett hvor de staar"), Lost(Sim, 2), 10.f * InkedRules::Share, 0.001f);
	TestEqual(TEXT("Den uten blekk gaar fri"), Lost(Sim, 3), 0.f);
	Run(Sim, 2.f);
	TestEqual(TEXT("Delt skade deles aldri videre"), Lost(Sim, 1), 10.f * InkedRules::Share, 0.001f);
	TestEqual(TEXT("Telles som effekt"), static_cast<float>(Sim.GetDamageDone(EHordeDamage::Effect)), 20.f * InkedRules::Share, 0.001f);

	Hit(Sim, 0, 5.f, EHordeDamage::Other);
	Run(Sim, 1.f);
	TestEqual(TEXT("En boss som tramper, deler ikke"), Lost(Sim, 1), 10.f * InkedRules::Share, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInkedCapTest, "Hordespill.Inked.TaketHolderVedStorHorde", InkedTest::Flags)
bool FInkedCapTest::RunTest(const FString& Parameters)
{
	using namespace InkedTest;
	TestEqual(TEXT("Alene faar den ingenting"), InkedRules::GetDamage(10.f, 10.f, 1.f), 0.f);
	TestEqual(TEXT("Taket"), InkedRules::GetDamage(10000.f, 0.f, 1.f), InkedRules::MaxPerShare);
	TestTrue(TEXT("Kort gjoer den sterkere, ogsaa ved taket"), InkedRules::GetDamage(10000.f, 0.f, 1.5f) > InkedRules::MaxPerShare);

	FHordeSim Sim(1);
	Sim.SetPopulation(1000, Player);
	for (int32 Index = 0; Index < Sim.Num(); ++Index) { Sim.ApplyEffect(Index, EHordeEffect::Inked); }
	for (int32 Index = 0; Index < 200; ++Index) { Hit(Sim, Index, 12.f); }
	Run(Sim, 0.5f);
	TestEqual(TEXT("Ett stort sveip toemmer ikke kartet"), Sim.GetAliveCount(), 1000);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInkedLateTest, "Hordespill.Inked.NyttMerkeFaarIkkeGammelSkade", InkedTest::Flags)
bool FInkedLateTest::RunTest(const FString& Parameters)
{
	using namespace InkedTest;
	for (const float Fps : { 30.f, 120.f })
	{
		FHordeSim Late(1);
		Fill(Late, 3);
		Late.AddEnemy(FVector2f(1500.f, -1500.f));
		Hit(Late, 0, 10.f);
		Run(Late, 0.2f, Fps);
		Late.ApplyEffect(3, EHordeEffect::Inked);
		Hit(Late, 1, 5.f);
		Run(Late, 0.5f, Fps);
		TestEqual(TEXT("Bare treffet etter merket"), Lost(Late, 3), 5.f * InkedRules::Share, 0.001f);
		TestEqual(TEXT("De som var merket, faar begge"), Lost(Late, 2), 15.f * InkedRules::Share, 0.001f);
		Hit(Late, 0, 10.f);
		Run(Late, 0.5f, Fps);
		TestEqual(TEXT("Neste deling er som for de andre"), Lost(Late, 3), 15.f * InkedRules::Share, 0.001f);
	}

	FHordeSim Fresh(1);
	Fill(Fresh, 2);
	Hit(Fresh, 0, 10.f);
	Run(Fresh, 0.1f);
	Fresh.ApplyEffect(1, EHordeEffect::Inked);
	Run(Fresh, 0.5f);
	TestEqual(TEXT("Et oppfrisket merke mister ingenting"), Lost(Fresh, 1), 10.f * InkedRules::Share, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInkedTimeTest, "Hordespill.Inked.LikVedAlleBildefrekvenser", InkedTest::Flags)
bool FInkedTimeTest::RunTest(const FString& Parameters)
{
	using namespace InkedTest;
	auto Share = [](float Fps)
	{
		FHordeSim Sim(1);
		Fill(Sim, 2);
		for (int32 Count = 0; Count < 4; ++Count)
		{
			Hit(Sim, 0, 4.f);
			Run(Sim, 0.5f, Fps);
		}
		return Lost(Sim, 1);
	};
	TestEqual(TEXT("30 og 240 bilder"), Share(30.f), Share(240.f), 0.01f);

	FHordeSim Sim(1);
	Fill(Sim, 2);
	Run(Sim, InkedRules::Time - 0.1f);
	TestTrue(TEXT("Holder tiden ut"), Sim.HasEffect(1, EHordeEffect::Inked));
	Run(Sim, 0.2f);
	TestFalse(TEXT("Toerker"), Sim.HasEffect(1, EHordeEffect::Inked));
	Hit(Sim, 0, 10.f);
	Run(Sim, 1.f);
	TestEqual(TEXT("Uten blekk deles ingenting"), Lost(Sim, 1), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInkedDeathTest, "Hordespill.Inked.DrapTellesOgRundenErOver", InkedTest::Flags)
bool FInkedDeathTest::RunTest(const FString& Parameters)
{
	using namespace InkedTest;
	FHordeSim Sim(1);
	Fill(Sim, 3);
	Hit(Sim, 1, 19.f);
	Run(Sim, 0.5f);
	Sim.ClearDeaths();
	Hit(Sim, 0, 15.f);
	Run(Sim, 0.5f);
	TestEqual(TEXT("Den svake doer av delt skade"), Sim.GetKillCount(), 1);
	TestEqual(TEXT("Og gir EXP"), Sim.GetDeaths().Num(), 1);
	TestEqual(TEXT("To igjen"), Sim.GetAliveCount(), 2);

	FHordeSim Over(1);
	Fill(Over, 2);
	Hit(Over, 0, 10.f);
	Run(Over, 1.f, 60.f, false);
	Run(Over, 1.f);
	TestEqual(TEXT("Etter runden deles ingenting, heller ikke senere"), Lost(Over, 1), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLureTest, "Hordespill.Lokkemat.FiendeneGaarTilDenOgTilbake", InkedTest::Flags)
bool FLureTest::RunTest(const FString& Parameters)
{
	using namespace InkedTest;
	const FVector2f Bait(-1000.f, 0.f);
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	Sim.AddEnemy(FVector2f(2500.f, 0.f));
	Sim.SetLure(Bait, 1500.f, 4.f);
	TestTrue(TEXT("Naer: til lokkemaaten"), Sim.GetTarget(FVector2f(0.f, 0.f), Player) == Bait);
	TestTrue(TEXT("Langt unna: til spilleren"), Sim.GetTarget(FVector2f(2500.f, 0.f), Player) == Player);
	Run(Sim, 2.f);
	TestTrue(TEXT("Den naere gaar mot lokkemaaten"), Sim.GetPosition(0).X < -100.f && Sim.GetPosition(0).Y < 50.f);
	TestTrue(TEXT("Den andre gaar mot spilleren"), Sim.GetPosition(1).Y > 100.f);
	Run(Sim, 2.1f);
	TestFalse(TEXT("Varer bare en stund"), Sim.HasLure());
	const float Before = Sim.GetPosition(0).Y;
	Run(Sim, 1.f);
	TestTrue(TEXT("Saa jager den spilleren igjen"), Sim.GetPosition(0).Y > Before + 50.f);

	Sim.SetLure(Bait, 1500.f, 4.f);
	Sim.Step(1.f / 60.f, Player, false);
	TestFalse(TEXT("Borte naar runden er over"), Sim.HasLure());

	FHordeSim Near(1);
	Near.AddEnemy(Bait + FVector2f(200.f, 0.f));
	Near.SetLure(Bait, 1500.f, 20.f);
	Run(Near, 6.f);
	const FVector2f Stopped = Near.GetPosition(0);
	Run(Near, 1.f);
	TestTrue(TEXT("Blir staaende ved den uten aa skjelve"), FVector2f::DistSquared(Stopped, Near.GetPosition(0)) < 1.f && FVector2f::DistSquared(Stopped, Bait) < 200.f * 200.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLureKindTest, "Hordespill.Lokkemat.LancerOgBosserBryrSegIkke", InkedTest::Flags)
bool FLureKindTest::RunTest(const FString& Parameters)
{
	using namespace InkedTest;
	auto Walk = [](EHordeKind Kind, bool bLure)
	{
		FHordeSim Sim(1);
		FMonsterSim Monsters;
		FEnemyShotSim Shots;
		Sim.AddEnemy(FVector2f(0.f, 0.f), Kind);
		if (bLure) { Sim.SetLure(FVector2f(-1000.f, 0.f), 1500.f, 10.f); }
		for (int32 Index = 0; Index < 120; ++Index)
		{
			Monsters.Step(1.f / 60.f, Player, Sim, Shots, true);
			Sim.Step(1.f / 60.f, Player, true);
		}
		return Sim.GetPosition(0);
	};
	TestTrue(TEXT("Lancer gaar som foer"), Walk(EHordeKind::Lancer, true) == Walk(EHordeKind::Lancer, false));
	TestTrue(TEXT("Thornback ogsaa"), Walk(EHordeKind::Thornback, true) == Walk(EHordeKind::Thornback, false));
	TestTrue(TEXT("Bossen ogsaa"), Walk(EHordeKind::Bellwether, true) == Walk(EHordeKind::Bellwether, false));
	TestTrue(TEXT("Skitter lar seg lokke"), Walk(EHordeKind::Skitter, true).X < -100.f);
	return true;
}

#endif
