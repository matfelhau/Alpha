#include "../EchoRules.h"
#include "../HordeSim.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace EchoTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f FarAway(-2900.f, -2900.f);

	void Hit(FHordeSim& Sim, float Damage, EHordeEffect Effect = EHordeEffect::Echo)
	{
		const FVector2f Point = Sim.GetPosition(0);
		Sim.HitAlongSegment(Point, Point, 1.f, Damage, 0.f, Effect);
	}

	void Run(FHordeSim& Sim, float Seconds, float Fps = 60.f, bool bChase = true)
	{
		const int32 Frames = FMath::RoundToInt(Seconds * Fps);
		for (int32 Index = 0; Index < Frames; ++Index) { Sim.Step(1.f / Fps, FarAway, bChase); }
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEchoOnceTest, "Hordespill.Echo.TrefferEnGangTilEtterToSekunder", EchoTest::Flags)
bool FEchoOnceTest::RunTest(const FString& Parameters)
{
	using namespace EchoTest;
	for (const float Fps : { 30.f, 60.f, 144.f, 500.f })
	{
		FHordeSim Sim(1);
		Sim.AddEnemy(FVector2f(0.f, 0.f));
		const float Full = Sim.GetState(0).Health;
		Hit(Sim, 4.f);
		Run(Sim, EchoRules::Delay - 0.1f, Fps);
		TestEqual(FString::Printf(TEXT("Ingenting foer tiden ved %.0f FPS"), Fps), Sim.GetState(0).Health, Full - 4.f, 0.001f);
		Run(Sim, 0.2f, Fps);
		const float After = Full - 4.f * (1.f + EchoRules::Share);
		TestEqual(FString::Printf(TEXT("Ekkoet slaar ved %.0f FPS"), Fps), Sim.GetState(0).Health, After, 0.001f);
		TestEqual(TEXT("Ett ekko aa tegne"), Sim.GetEchoes().Num(), 1);
		TestFalse(TEXT("Ingenting henger igjen"), Sim.HasEffect(0, EHordeEffect::Echo));
		Run(Sim, EchoRules::Delay * 3.f, Fps);
		TestEqual(TEXT("Ekkoet lager ikke et nytt"), Sim.GetState(0).Health, After, 0.001f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEchoGatherTest, "Hordespill.Echo.FlereTreffSamlesISammeEkko", EchoTest::Flags)
bool FEchoGatherTest::RunTest(const FString& Parameters)
{
	using namespace EchoTest;
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	const float Full = Sim.GetState(0).Health;
	Hit(Sim, 2.f);
	Run(Sim, 1.f);
	Hit(Sim, 3.f);
	// Et treff fra et annet element er ikke med.
	Hit(Sim, 1.f, EHordeEffect::Soaked);
	Run(Sim, 1.1f);
	TestEqual(TEXT("Begge treffene er med, og det siste utsetter ikke"), Sim.GetState(0).Health, Full - 6.f - 5.f * EchoRules::Share, 0.001f);
	Hit(Sim, 1.f);
	Run(Sim, EchoRules::Delay + 0.1f);
	TestEqual(TEXT("Neste ekko starter paa null"), Sim.GetState(0).Health, Full - 7.f - 6.f * EchoRules::Share, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEchoKillTest, "Hordespill.Echo.DreperEnGangOgDoerMedFienden", EchoTest::Flags)
bool FEchoKillTest::RunTest(const FString& Parameters)
{
	using namespace EchoTest;
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(0.f, 0.f));
	Sim.AddEnemy(FVector2f(1000.f, 0.f));
	Hit(Sim, Hordespill::FireballDamage);
	TestEqual(TEXT("Lever etter treffet"), Sim.GetAliveCount(), 2);
	Run(Sim, EchoRules::Delay + 0.1f);
	TestEqual(TEXT("Ett treff og ekkoet er nok"), Sim.GetKillCount(), 1);
	TestEqual(TEXT("Ett drap aa gi EXP for"), Sim.GetDeaths().Num(), 1);
	TestEqual(TEXT("Den andre er uskadd"), Sim.GetState(0).Health, Hordespill::EnemyHealth);

	FHordeSim Early(1);
	Early.AddEnemy(FVector2f(0.f, 0.f));
	Hit(Early, 1.f);
	Hit(Early, 1000.f, EHordeEffect::None);
	Early.AddEnemy(FVector2f(0.f, 0.f));
	Run(Early, EchoRules::Delay + 0.5f);
	TestEqual(TEXT("Doed foer ekkoet: ingenting slaar"), Early.GetEchoes().Num(), 0);
	TestEqual(TEXT("En ny fiende samme sted arver det ikke"), Early.GetState(0).Health, Hordespill::EnemyHealth);

	FHordeSim Over(1);
	Over.AddEnemy(FVector2f(0.f, 0.f));
	Hit(Over, Hordespill::FireballDamage);
	Run(Over, 5.f, 60.f, false);
	TestEqual(TEXT("Ingen drap etter at runden er over"), Over.GetKillCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEchoCrowdTest, "Hordespill.Echo.MangeSamtidigOgSterkereMedKort", EchoTest::Flags)
bool FEchoCrowdTest::RunTest(const FString& Parameters)
{
	using namespace EchoTest;
	FHordeSim Sim(1);
	for (int32 Index = 0; Index < 1000; ++Index) { Sim.AddEnemy(FVector2f((Index % 40) * 120.f - 2400.f, (Index / 40) * 120.f - 1500.f)); }
	Sim.HitBurst(FVector2f(0.f, 0.f), 6000.f, Hordespill::FireballDamage, 0.f, 0.f, EHordeEffect::Echo);
	Run(Sim, EchoRules::Delay + 0.1f);
	TestEqual(TEXT("Alle ekkoene slaar"), Sim.GetKillCount(), 1000);
	TestEqual(TEXT("Men bare noen tegnes"), Sim.GetEchoes().Num(), FHordeSim::MaxEchoes);

	FHordeSim Strong(1);
	Strong.SetEffectStrength(1.5f);
	Strong.AddEnemy(FVector2f(0.f, 0.f));
	Hit(Strong, 4.f);
	Run(Strong, EchoRules::Delay + 0.1f);
	TestEqual(TEXT("Kortet gjoer ekkoet sterkere"), Strong.GetState(0).Health, Hordespill::EnemyHealth - 4.f - 4.f * EchoRules::Share * 1.5f, 0.001f);
	return true;
}

#endif
