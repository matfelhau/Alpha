#include "../ChordSim.h"
#include "../Evner/DropSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace DropTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Takten og kjeden sammen, som i spillet: foerst takten, saa trykket, saa Step. */
	struct FPlayer
	{
		FBeatClock Clock = FBeatClock(120.f);
		FDropSim Drop;
		int32 Breaks = 0;

		/** Trykker Offset sekunder fra hvert slag i Seconds sekunder. */
		void Play(float Seconds, float Offset, TFunctionRef<float(int32)> Next)
		{
			double Time = 0.0;
			double Press = 0.5 + Offset;
			for (int32 Frame = 0; Time < Seconds; ++Frame)
			{
				const float Delta = Next(Frame);
				Time += Delta;
				Clock.Advance(Delta);
				for (; Press <= Time; Press += 0.5) { Drop.Press(Clock); }
				Breaks += Drop.Step(Delta, Clock) ? 1 : 0;
			}
		}

		void Wait(float Seconds)
		{
			for (int32 Frame = 0; Frame < FMath::RoundToInt(Seconds * 100.f); ++Frame)
			{
				Clock.Advance(0.01f);
				Breaks += Drop.Step(0.01f, Clock) ? 1 : 0;
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDropRateTest, "Hordespill.Drop.KjedenErLikVedAlleBildefrekvenser", DropTest::Flags)
bool FDropRateTest::RunTest(const FString&)
{
	for (const int32 Fps : { 30, 60, 144, 300 })
	{
		// Litt for tidlig, midt paa og litt for sent er alle paa takten.
		for (const float Offset : { -0.09f, 0.f, 0.09f })
		{
			DropTest::FPlayer Player;
			Player.Play(3.3f, Offset, [Fps](int32) { return 1.f / Fps; });
			TestEqual(FString::Printf(TEXT("Seks slag ved %d FPS"), Fps), Player.Drop.GetChain(), 6);
			TestEqual(TEXT("Aldri brutt"), Player.Breaks, 0);
		}
	}
	FRandomStream Random(7);
	DropTest::FPlayer Uneven;
	Uneven.Play(20.f, 0.f, [&Random](int32) { return Random.FRandRange(0.002f, 0.06f); });
	TestEqual(TEXT("Ujevne bilder bryter ikke kjeden"), Uneven.Breaks, 0);
	TestEqual(TEXT("Kjeden stopper paa taket"), Uneven.Drop.GetChain(), FDropSettings().MaxChain);
	TestTrue(TEXT("Full"), Uneven.Drop.IsFull());
	TestEqual(TEXT("Dobbel skade paa taket"), Uneven.Drop.GetDamage(), 2.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDropBreakTest, "Hordespill.Drop.BomOgMistetSlagBryterKjeden", DropTest::Flags)
bool FDropBreakTest::RunTest(const FString&)
{
	const auto Steady = [](int32) { return 0.01f; };
	DropTest::FPlayer Missed;
	Missed.Play(2.02f, 0.f, Steady);
	TestEqual(TEXT("Fire paa rad"), Missed.Drop.GetChain(), 4);
	TestTrue(TEXT("Kjeden gir sterkere og stoerre ringer"), Missed.Drop.GetDamage() > 1.4f && Missed.Drop.GetArea() > 1.1f);
	Missed.Wait(0.5f);
	TestEqual(TEXT("Hun rekker fortsatt det neste slaget"), Missed.Drop.GetChain(), 4);
	Missed.Wait(0.2f);
	TestEqual(TEXT("Slaget gikk forbi"), Missed.Drop.GetChain(), 0);
	TestEqual(TEXT("Meldt en gang"), Missed.Breaks, 1);
	TestEqual(TEXT("Vanlig skade igjen"), Missed.Drop.GetDamage(), 1.f);

	DropTest::FPlayer Off;
	Off.Play(2.02f, 0.f, Steady);
	TestTrue(TEXT("Dobbelttrykk paa samme slag"), Off.Drop.Press(Off.Clock) == EDropPress::Again);
	TestEqual(TEXT("Verken bygger eller bryter"), Off.Drop.GetChain(), 4);
	Off.Wait(0.23f);
	TestTrue(TEXT("Midt mellom to slag"), Off.Drop.Press(Off.Clock) == EDropPress::Miss);
	TestEqual(TEXT("Kjeden er brutt"), Off.Drop.GetChain(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDropPauseTest, "Hordespill.Drop.PauseOgHakkBryterIkkeKjeden", DropTest::Flags)
bool FDropPauseTest::RunTest(const FString&)
{
	DropTest::FPlayer Player;
	Player.Play(1.52f, 0.f, [](int32) { return 0.01f; });
	for (int32 Frame = 0; Frame < 1000; ++Frame)
	{
		Player.Clock.Advance(0.f);
		Player.Drop.Step(0.f, Player.Clock);
	}
	TestEqual(TEXT("Pause"), Player.Drop.GetChain(), 3);
	// To slag faller i samme bilde, og ingen kunne ha truffet dem.
	Player.Clock.Advance(1.2f);
	Player.Drop.Step(1.2f, Player.Clock);
	TestEqual(TEXT("Hakk"), Player.Drop.GetChain(), 3);
	Player.Wait(0.3f);
	TestTrue(TEXT("Neste slag kan treffes"), Player.Drop.Press(Player.Clock) == EDropPress::Hit);
	TestEqual(TEXT("Kjeden fortsetter"), Player.Drop.GetChain(), 4);
	Player.Clock.Reset();
	Player.Drop.Reset();
	TestTrue(TEXT("Et trykk foer foerste slag straffes ikke"), Player.Drop.Press(Player.Clock) == EDropPress::Again);
	TestEqual(TEXT("Ny runde"), Player.Drop.GetChain(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEncoreTest, "Hordespill.Encore.SpillerDeSisteRingeneSamtidig", DropTest::Flags)
bool FEncoreTest::RunTest(const FString&)
{
	const FChordSettings Settings;
	FChordSim Chord;
	TestEqual(TEXT("Ingenting aa spille foer foerste slag"), Chord.Encore(), 0);
	TestFalse(TEXT("Kan ikke brukes ennaa"), Chord.CanEncore());
	auto Ignore = [](FChordRing&, float) {};
	for (int32 Beat = 1; Beat <= 7; ++Beat)
	{
		Chord.Play(FVector2f(Beat * 1000.f, 0.f), Beat, 0.f, 1.f, Beat);
		Chord.Step(2.f, Ignore);
	}
	TestEqual(TEXT("De vanlige er ferdige"), Chord.GetRings().Num(), 0);
	TestEqual(TEXT("De fem siste"), Chord.Encore(), Settings.EncoreRings);
	if (!TestEqual(TEXT("Alle paa en gang"), Chord.GetRings().Num(), Settings.EncoreRings)) { return false; }
	for (int32 Index = 0; Index < Settings.EncoreRings; ++Index)
	{
		const FChordRing& Ring = Chord.GetRings()[Index];
		TestEqual(TEXT("Der den ble slaatt"), Ring.Center.X, (Index + 3) * 1000.f);
		TestEqual(TEXT("Like sterk som da"), Ring.Power, Index + 3.f);
		TestTrue(TEXT("Merket, og starter paa nytt"), Ring.Source == EHordeDamage::Burst && Ring.Age == 0.f);
	}

	// Staar hun stille, treffer alle fem samme fiende, og skaden telles for seg.
	FChordSim Still;
	for (int32 Beat = 1; Beat <= 5; ++Beat) { Still.Play(FVector2f(0.f, 0.f), Beat, 0.f); Still.Step(2.f, Ignore); }
	Still.Encore();
	FHordeSim Horde(3);
	Horde.AddEnemy(FVector2f(200.f, 0.f), EHordeKind::Thornback);
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		Still.Step(1.f / 60.f, [&](FChordRing& Ring, float Radius)
		{
			Horde.HitInCircle(Ring.Center, Radius, Still.GetDamage(FUpgradeFactors(), Ring.Power), 0.f, EHordeEffect::None, Ring.Struck, [](const FHordeSimHit&) {}, EHordeDamage::Burst);
		});
	}
	TestEqual(TEXT("Fem treff"), static_cast<float>(Horde.GetDamageDone(EHordeDamage::Burst)), 5.f * Settings.Damage);
	Still.Reset();
	TestFalse(TEXT("Ny runde husker ingen ringer"), Still.CanEncore());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDropHitchTest, "Hordespill.Drop.TaalerEtTregtBilde", DropTest::Flags)
bool FDropHitchTest::RunTest(const FString&)
{
	FBeatClock Clock;
	FDropSim Drop;
	auto Frame = [&](float Seconds, bool bPress)
	{
		Clock.Advance(Seconds);
		const EDropPress Answer = bPress ? Drop.Press(Clock, Seconds) : EDropPress::Again;
		Drop.Step(Seconds, Clock);
		return Answer;
	};
	Frame(Clock.GetBeatLength() - 0.05f, false);
	TestTrue(TEXT("Slaget og trykket kom i samme trege bilde"), Frame(0.25f, true) == EDropPress::Hit);
	TestEqual(TEXT("Kjeden holder"), Drop.GetChain(), 1);
	TestTrue(TEXT("Like etter, i et vanlig bilde, er det samme slag"), Frame(0.016f, true) != EDropPress::Hit);
	return true;
}

#endif
