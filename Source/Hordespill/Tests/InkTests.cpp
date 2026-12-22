#include "../Evner/BlazeSim.h"
#include "../Evner/InkSim.h"
#include "../HordeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace InkTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FVector2f Origin(0.f, 0.f);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInkStrokeTest, "Hordespill.Blekk.StroeketMerkerDemForan", InkTest::Flags)
bool FInkStrokeTest::RunTest(const FString&)
{
	using namespace InkTest;
	for (const int32 Fps : { 5, 30, 60, 240 })
	{
		FHordeSim Horde(1);
		Horde.AddEnemy(FVector2f(120.f, 0.f), EHordeKind::Thornback);
		Horde.AddEnemy(FVector2f(420.f, 70.f), EHordeKind::Thornback);
		Horde.AddEnemy(FVector2f(-350.f, 0.f), EHordeKind::Thornback);
		FLongStrokeSim Ink;
		Ink.Paint(Origin, FVector2f(1.f, 0.f), 1.f);
		int32 Hits = 0;
		for (int32 Frame = 0; Frame < Fps * 2; ++Frame)
		{
			Ink.Step(1.f / Fps, [&](FLongStrokeSim::FStroke& Stroke, const FVector2f& Painted)
			{
				const FVector2f Half = Painted * 0.5f;
				Horde.HitInCircle(Stroke.Start + Half, FMath::Sqrt(Half.SizeSquared()) + Stroke.Radius, 1.f, 0.f, EHordeEffect::Inked, Stroke.Struck,
					[&](const FVector2f& Offset, float EnemyRadius) { return IsNearSegment(Offset + Half, Painted, Stroke.Radius + EnemyRadius); }, [&Hits](const FHordeSimHit&) { ++Hits; });
			});
		}
		TestEqual(TEXT("De to foran, en gang hver"), Hits, 2);
		TestTrue(TEXT("Med blekk paa seg"), Horde.HasEffect(0, EHordeEffect::Inked) && Horde.HasEffect(1, EHordeEffect::Inked));
		TestFalse(TEXT("Ikke den bak"), Horde.HasEffect(2, EHordeEffect::Inked));
		TestEqual(TEXT("Stroeket toerker"), Ink.GetStrokes().Num(), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInkDraftTest, "Hordespill.Blekk.KopienSprekkerEnGang", InkTest::Flags)
bool FInkDraftTest::RunTest(const FString&)
{
	for (const int32 Fps : { 10, 60, 240 })
	{
		FSecondDraftSim Draft;
		TestFalse(TEXT("Ingenting foer den er laget"), Draft.Step(1.f));
		Draft.Begin(FVector2f(50.f, 0.f));
		int32 Bursts = 0;
		float When = 0.f;
		for (int32 Frame = 1; Frame <= Fps * 8; ++Frame)
		{
			if (!Draft.Step(1.f / Fps)) { continue; }
			++Bursts;
			When = static_cast<float>(Frame) / Fps;
		}
		TestEqual(TEXT("En gang"), Bursts, 1);
		TestEqual(TEXT("Etter fire sekunder"), When, Draft.GetSettings().Time, 0.11f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFrozenStrikeTest, "Hordespill.Blekk.DeMerkedeStivnerOgTreffes", InkTest::Flags)
bool FFrozenStrikeTest::RunTest(const FString&)
{
	using namespace InkTest;
	for (const FFrozenSettings& Settings : { FFrozenSettings(), InkNumbers::GetFinalPage() })
	{
		FHordeSim Horde(1);
		Horde.AddEnemy(FVector2f(1200.f, 0.f));
		Horde.AddEnemy(FVector2f(500.f, 0.f));
		Horde.AddEnemy(FVector2f(0.f, 900.f));
		FFrozenSim Frozen(Settings);
		TestFalse(TEXT("Ingen er merket"), Frozen.Begin(Horde, EHordeEffect::Inked, Origin));
		Horde.ApplyEffect(0, EHordeEffect::Inked);
		Horde.ApplyEffect(1, EHordeEffect::Inked);
		TestTrue(TEXT("To er merket"), FFrozenSim::HasAtLeast(Horde, EHordeEffect::Inked, 2) && !FFrozenSim::HasAtLeast(Horde, EHordeEffect::Inked, 3));
		TestTrue(TEXT("Starter"), Frozen.Begin(Horde, EHordeEffect::Inked, Origin));
		TArray<FVector2f> Struck;
		float Time = 0.f;
		float First = 0.f;
		for (int32 Frame = 0; Frame < 120; ++Frame)
		{
			Time += 1.f / 60.f;
			Frozen.Step(1.f / 60.f, Horde, 1.f, EHordeDamage::Burst, [&](const FVector2f& Place)
			{
				if (Struck.Num() == 0) { First = Time; }
				Struck.Add(Place);
			});
			Horde.Step(1.f / 60.f, Origin, true);
		}
		TestEqual(TEXT("Begge treffes en gang"), Struck.Num(), 2);
		TestTrue(TEXT("Etter at de har staatt stille"), First >= Settings.FreezeTime);
		TestTrue(TEXT("Den naermeste foerst, og nesten der den var"), Struck.Num() == 2 && Struck[0].X > 440.f && Struck[0].X < 520.f && Struck[1].X > 1100.f);
		TestEqual(TEXT("Vanlige fiender doer, og den uten merke lever"), Horde.GetAliveCount(), 1);
		TestFalse(TEXT("Ferdig"), Frozen.IsRunning());
		TestTrue(TEXT("En stor mister mer"), Settings.GetDamage(300.f, 1.f, false) > Settings.GetDamage(20.f, 1.f, false));
		TestEqual(TEXT("En boss tar bare vanlig skade"), Settings.GetDamage(5000.f, 1.f, true), Settings.Damage);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFrozenDeadTest, "Hordespill.Blekk.EnSomDoerMensDeStaarStille", InkTest::Flags)
bool FFrozenDeadTest::RunTest(const FString&)
{
	using namespace InkTest;
	FHordeSim Horde(1);
	Horde.AddEnemy(FVector2f(300.f, 0.f), EHordeKind::Thornback);
	Horde.AddEnemy(FVector2f(500.f, 0.f), EHordeKind::Thornback);
	for (int32 Index = 0; Index < 2; ++Index) { Horde.ApplyEffect(Index, EHordeEffect::Inked); }
	FFrozenSim Page(InkNumbers::GetFinalPage());
	TestTrue(TEXT("Begge stivner"), Page.Begin(Horde, EHordeEffect::Inked, Origin));
	// Et annet angrep dreper den ene. Den ligger i horden uten plass til neste steg.
	Horde.HitOne(0, FVector2f(0.f, 0.f), 1.0e6f, 0.f, EHordeEffect::None, EHordeDamage::Basic);
	TestFalse(TEXT("Den ene er doed"), Horde.IsAlive(0));
	int32 Struck = 0;
	for (int32 Frame = 0; Frame < 90; ++Frame) { Page.Step(1.f / 60.f, Horde, 1.f, EHordeDamage::Burst, [&Struck](const FVector2f&) { ++Struck; }); }
	TestEqual(TEXT("Bare den levende treffes"), Struck, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFrozenReuseTest, "Hordespill.Blekk.NyFiendePaaSammePlass", InkTest::Flags)
bool FFrozenReuseTest::RunTest(const FString&)
{
	using namespace InkTest;
	constexpr float Dt = 1.f / 60.f;
	for (const FFrozenSettings& Settings : { FFrozenSettings(), InkNumbers::GetFinalPage() })
	{
		FHordeSim Horde(1);
		// Langt ute, saa treffet kommer sent.
		Horde.AddEnemy(FVector2f(1400.f, 0.f), EHordeKind::Thornback);
		Horde.ApplyEffect(0, EHordeEffect::Inked);
		const int32 Slot = Horde.GetState(0).Slot;
		const int32 Id = Horde.GetState(0).Id;
		FFrozenSim Page(Settings);
		TestTrue(TEXT("Den gamle stivner"), Page.Begin(Horde, EHordeEffect::Inked, Origin));
		Horde.HitOne(0, FVector2f(0.f, 0.f), 1.0e6f, 0.f, EHordeEffect::None, EHordeDamage::Basic);

		// Plassen blir ledig naar den er ferdig med aa falle, foer treffet kommer.
		int32 Struck = 0;
		auto Step = [&]
		{
			Page.Step(Dt, Horde, 1.f, EHordeDamage::Burst, [&Struck](const FVector2f&) { ++Struck; });
			Horde.Step(Dt, Origin, false);
		};
		for (float Time = 0.f; Time < FHordeSim::DeathDuration + 2.f * Dt; Time += Dt) { Step(); }
		TestTrue(TEXT("En ny kommer foer treffet"), Horde.AddEnemy(FVector2f(1400.f, 0.f), EHordeKind::Thornback) && Page.IsRunning());
		const int32 New = Horde.Num() - 1;
		TestTrue(TEXT("Samme plass, men en annen fiende"), Horde.GetState(New).Slot == Slot && Horde.GetState(New).Id != Id);
		Horde.ApplyEffect(New, EHordeEffect::Inked);
		TestTrue(TEXT("Den nye staar ikke i listen"), Page.GetHeld()[Slot] == Id);
		Step();
		TestEqual(TEXT("Den nye gaar videre"), Horde.GetState(New).Stun, 0.f);
		for (int32 Frame = 0; Frame < 90; ++Frame) { Step(); }
		TestTrue(TEXT("og faar ikke sluttskaden"), !Page.IsRunning() && Struck == 0 && Horde.GetState(New).Health == Horde.GetState(New).MaxHealth);
	}
	return true;
}

#endif
