#include "../Fiender/EnemyShotSim.h"
#include "../HordeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace FiendeTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr float Frame = 1.f / 60.f;
	const FVector2f Far(-2900.f, -2900.f);
	constexpr EHordeKind AllKinds[] = { EHordeKind::Gloamling, EHordeKind::Skitter, EHordeKind::Thornback, EHordeKind::Lancer, EHordeKind::Lampwisp, EHordeKind::Bellwether, EHordeKind::MotherLantern };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyKindsHitTest, "Hordespill.Fiender.AlleTyperKanFinnesOgTreffes", FiendeTest::Flags)
bool FEnemyKindsHitTest::RunTest(const FString& Parameters)
{
	using namespace FiendeTest;
	for (const EHordeKind Kind : AllKinds)
	{
		FHordeSim Sim(1);
		TestTrue(TEXT("Kommer inn"), Sim.AddEnemy(FVector2f(1000.f, 0.f), Kind));
		const float Radius = Sim.GetRadius(0);
		TestEqual(TEXT("Finnes"), Sim.FindNearest(FVector2f(0.f, 0.f), 2000.f), 0);

		const FHordeSimHit Hit = Sim.HitAlongSegment(FVector2f(0.f, 0.f), FVector2f(2000.f, 0.f), 10.f, 1.f, 0.f);
		TestTrue(TEXT("Treffes av kule"), Hit.bHit);
		TestEqual(TEXT("Ved overflaten"), Hit.Time * 2000.f, 1000.f - Radius - 10.f, 1.f);

		TBitArray<> Struck(false, FHordeSim::MaxSlots);
		int32 Hits = 0;
		for (int32 Try = 0; Try < 2; ++Try)
		{
			Sim.HitInCircle(FVector2f(1000.f - Radius - 50.f, 0.f), 60.f, 1.f, 0.f, EHordeEffect::None, Struck, [&Hits](const FHordeSimHit&) { ++Hits; });
		}
		TestEqual(TEXT("Treffes en gang av omraadeskade, i kanten"), Hits, 1);
		TestTrue(TEXT("Beroerer"), Sim.FindTouching(FVector2f(1000.f - Radius - Hordespill::PlayerRadius, 0.f)) == 0);

		Sim.HitAlongSegment(FVector2f(0.f, 0.f), FVector2f(2000.f, 0.f), 10.f, 100000.f, 0.f);
		TestEqual(TEXT("Doedsfallet husker typen"), static_cast<int32>(Sim.GetDeaths()[0].Kind), static_cast<int32>(Kind));
		TestEqual(TEXT("Ingen levende av typen"), Sim.GetAliveCount(Kind), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyKindsSlotTest, "Hordespill.Fiender.HverTypeHarEgneTegneplasser", FiendeTest::Flags)
bool FEnemyKindsSlotTest::RunTest(const FString& Parameters)
{
	using namespace FiendeTest;
	FHordeSim Sim(2);
	FRandomStream Random(4);
	bool bValid = true;
	for (int32 Round = 0; Round < 300; ++Round)
	{
		for (const EHordeKind Kind : AllKinds) { Sim.AddEnemy(FVector2f(static_cast<float>(Random.FRandRange(-2800.0, 2800.0)), static_cast<float>(Random.FRandRange(-2800.0, 2800.0))), Kind); }
		Sim.HitAlongSegment(Far, FVector2f(2900.f, static_cast<float>(Random.FRandRange(-2900.0, 2900.0))), 60.f, 100000.f, 0.f);
		Sim.Step(Frame, Far, true);
		TArray<bool> Taken;
		Taken.Init(false, FHordeSim::MaxSlots);
		auto Check = [&](int32 Slot, EHordeKind Kind)
		{
			const int32 First = EnemyKinds::FirstSlot(Kind);
			bValid &= Slot >= First && Slot < First + EnemyKinds::Get(Kind).Slots && !Taken[Slot];
			Taken[Slot] = true;
		};
		for (int32 Index = 0; Index < Sim.Num(); ++Index) { if (Sim.IsAlive(Index)) { Check(Sim.GetState(Index).Slot, Sim.GetState(Index).Kind); } }
		for (const FHordeDying& Dead : Sim.GetDying()) { Check(Dead.Slot, Dead.Kind); }
	}
	TestTrue(TEXT("Ingen deler plass"), bValid);
	TestTrue(TEXT("Taket per type holder"), Sim.GetAliveCount(EHordeKind::Thornback) <= EnemyKinds::Get(EHordeKind::Thornback).MaxAlive);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyLargeTest, "Hordespill.Fiender.StoreSkyverHordenUnna", FiendeTest::Flags)
bool FEnemyLargeTest::RunTest(const FString& Parameters)
{
	using namespace FiendeTest;
	FHordeSim Sim(3);
	Sim.SetPopulation(300, FVector2f(0.f, 0.f));
	Sim.AddEnemy(FVector2f(900.f, 0.f), EHordeKind::Bellwether);
	Sim.AddEnemy(FVector2f(-900.f, 0.f), EHordeKind::Thornback);
	for (int32 Index = 0; Index < 600; ++Index) { Sim.Step(Frame, FVector2f(0.f, 0.f), true); }
	float Smallest = 10.f;
	bool bNearPlayer = false;
	for (int32 A = 0; A < Sim.Num(); ++A)
	{
		if (!EnemyKinds::IsLarge(Sim.GetState(A).Kind)) { continue; }
		bNearPlayer |= Sim.GetPosition(A).Size() < Sim.GetRadius(A) + Hordespill::PlayerRadius + 30.f;
		for (int32 B = 0; B < Sim.Num(); ++B)
		{
			if (A != B) { Smallest = FMath::Min(Smallest, (Sim.GetPosition(A) - Sim.GetPosition(B)).Size() / (Sim.GetRadius(A) + Sim.GetRadius(B))); }
		}
	}
	TestTrue(TEXT("Kommer fram gjennom horden"), bNearPlayer);
	TestTrue(FString::Printf(TEXT("Ingen staar inne i en stor fiende (%.2f)"), Smallest), Smallest > 0.65f);

	// En boss tar med seg det som staar i veien, men ikke seg selv.
	int32 Boss = INDEX_NONE;
	for (int32 Index = 0; Index < Sim.Num(); ++Index) { if (Sim.GetState(Index).Kind == EHordeKind::Bellwether) { Boss = Index; } }
	const float Before = Sim.GetState(Boss).Health;
	TestTrue(TEXT("Tramper ned horden"), Sim.Trample(Sim.GetPosition(Boss), 260.f, 1000.f, 500.f, Sim.GetState(Boss).Slot) > 0);
	TestEqual(TEXT("Skader ikke seg selv"), Sim.GetState(Boss).Health, Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyDriveTest, "Hordespill.Fiender.HjernenStyrerFarten", FiendeTest::Flags)
bool FEnemyDriveTest::RunTest(const FString& Parameters)
{
	using namespace FiendeTest;
	FHordeSim Sim(5);
	Sim.AddEnemy(FVector2f(400.f, 0.f), EHordeKind::Bellwether);
	Sim.EditState(0).bDriven = true;
	Sim.EditState(0).bThroughPlayer = true;
	Sim.EditState(0).Drive = FVector2f(-900.f, 0.f);
	for (int32 Index = 0; Index < 60; ++Index) { Sim.Step(Frame, FVector2f(0.f, 0.f), true); }
	const float X = Sim.GetPosition(0).X;
	TestTrue(FString::Printf(TEXT("Stormer rett gjennom spilleren (%.0f)"), X), X < -300.f);

	// Stopper den oppaa spilleren, glir den rolig ut.
	Sim.EditState(0).Drive = FVector2f(0.f, 0.f);
	Sim.EditState(0).bThroughPlayer = false;
	const FVector2f Player = Sim.GetPosition(0) + FVector2f(20.f, 0.f);
	float Largest = 0.f;
	for (int32 Index = 0; Index < 60; ++Index)
	{
		const FVector2f Before = Sim.GetPosition(0);
		Sim.Step(Frame, Player, true);
		Largest = FMath::Max(Largest, (Sim.GetPosition(0) - Before).Size());
	}
	TestTrue(FString::Printf(TEXT("Hopper ikke (%.0f cm)"), Largest), Largest < 45.f);
	TestTrue(TEXT("Er ute av spilleren"), (Sim.GetPosition(0) - Player).Size() > Sim.GetRadius(0) + Hordespill::PlayerRadius - 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyShotTest, "Hordespill.Fiender.KulerTrefferVedAlleBildefrekvenser", FiendeTest::Flags)
bool FEnemyShotTest::RunTest(const FString& Parameters)
{
	for (const float Fps : { 5.f, 30.f, 60.f, 300.f })
	{
		FEnemyShotSim Shots;
		FEnemyShot Shot;
		Shot.Position = FVector2f(500.f, 0.f);
		Shot.Velocity = FVector2f(-400.f, 0.f);
		Shots.Add(Shot);
		Shot.Position = FVector2f(500.f, 200.f);
		Shots.Add(Shot);
		int32 Hits = 0;
		for (int32 Index = 0; Index < static_cast<int32>(3.f * Fps); ++Index) { Shots.Step(1.f / Fps, FVector2f(0.f, 0.f), true, [&Hits](const FEnemyShot&) { ++Hits; return true; }); }
		TestEqual(FString::Printf(TEXT("Ett treff ved %.0f FPS"), Fps), Hits, 1);
		TestEqual(TEXT("Den som bommer, flyr videre"), Shots.GetShots().Num(), 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDamageDoneTest, "Hordespill.Fiender.SkadenTellesPerKilde", FiendeTest::Flags)
bool FDamageDoneTest::RunTest(const FString& Parameters)
{
	using namespace FiendeTest;
	FHordeSim Sim(6);
	auto Done = [&Sim](EHordeDamage Source) { return static_cast<float>(Sim.GetDamageDone(Source)); };
	const FVector2f Point(0.f, 0.f);
	Sim.AddEnemy(Point);
	// Bare livet som er igjen, teller.
	Sim.HitAlongSegment(Point, Point, 1.f, 5.f, 0.f);
	TBitArray<> Struck(false, FHordeSim::MaxSlots);
	Sim.HitInCircle(Point, 10.f, 1000.f, 0.f, EHordeEffect::None, Struck, [](const FHordeSimHit&) {}, EHordeDamage::Burst);
	TestEqual(TEXT("Grunnangrepet"), Done(EHordeDamage::Basic), 5.f);
	TestEqual(TEXT("Burst"), Done(EHordeDamage::Burst), Hordespill::EnemyHealth - 5.f);

	Sim.Step(Frame, Far, true);
	Sim.AddEnemy(Point, EHordeKind::Bellwether);
	Sim.HitAlongSegment(Point, Point, 1.f, 10.f, 0.f, EHordeEffect::Burning, EHordeDamage::Trail);
	for (int32 Index = 0; Index < 300; ++Index) { Sim.Step(Frame, Far, true); }
	TestEqual(TEXT("Trail paa en boss"), Done(EHordeDamage::Trail), 10.f);
	TestEqual(TEXT("Brannen for seg"), Done(EHordeDamage::Effect), ElementEffects::BurnPerSecond * ElementEffects::BurnTime, 0.02f);

	const FVector2f Boss = Sim.GetPosition(0);
	Sim.AddEnemy(Boss);
	Sim.Trample(Boss, 300.f, 1000.f, 0.f, Sim.GetState(0).Slot);
	TestEqual(TEXT("Trampet ned av bossen"), Done(EHordeDamage::Other), Hordespill::EnemyHealth);
	float Sum = 0.f;
	for (int32 Source = 0; Source < static_cast<int32>(EHordeDamage::Count); ++Source) { Sum += Done(static_cast<EHordeDamage>(Source)); }
	TestEqual(TEXT("Summen er alt livet som er borte"), Sum, 2.f * Hordespill::EnemyHealth + Sim.GetState(0).MaxHealth - Sim.GetState(0).Health, 0.05f);

	Sim.Reset(6);
	TestEqual(TEXT("Ny runde starter paa null"), Done(EHordeDamage::Basic) + Done(EHordeDamage::Burst) + Done(EHordeDamage::Effect), 0.f);
	return true;
}

#endif
