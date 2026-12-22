#include "../Fiender/MonsterSim.h"
#include "../PickupSim.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace MonsterTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr float Frame = 1.f / 60.f;
	const FVector2f Center(0.f, 0.f);
	constexpr EHordeKind Monsters[] = { EHordeKind::Skitter, EHordeKind::Thornback, EHordeKind::Lancer, EHordeKind::Lampwisp };
	constexpr int32 Rates[] = { 30, 60, 144, 500 };

	/** Hele kampen slik AHordeManager kjoerer den, uten tegning. */
	struct FFight
	{
		FHordeSim Horde;
		FMonsterSim Brain;
		FEnemyShotSim Shots;
		FVector2f Player = FVector2f(0.f, 0.f);
		int32 OrbHits = 0;
		int32 NewOrbs = 0;
		/** Hoeyeste beroeringsskade saa langt. */
		float WorstTouch = 0.f;

		explicit FFight(int32 Seed = 1) : Horde(Seed) {}

		void Step(float Delta, bool bChase = true)
		{
			const int32 Before = Shots.GetShots().Num();
			Brain.Step(Delta, Player, Horde, Shots, bChase);
			NewOrbs += Shots.GetShots().Num() - Before;
			Horde.Step(Delta, Player, bChase);
			Shots.Step(Delta, Player, bChase, [this](const FEnemyShot&) { ++OrbHits; return true; });
			const int32 Toucher = Horde.FindTouching(Player);
			if (Toucher != INDEX_NONE) { WorstTouch = FMath::Max(WorstTouch, Horde.GetTouchDamage(Toucher)); }
			Horde.ClearDeaths();
			Horde.ClearWaves();
		}

		void Run(float Seconds, int32 Fps = 60)
		{
			for (int32 Index = 0; Index < FMath::RoundToInt(Seconds * Fps); ++Index) { Step(1.f / Fps); }
		}
	};

	float Distance(const FFight& Fight, int32 Index = 0) { return (Fight.Horde.GetPosition(Index) - Fight.Player).Size(); }
	const FHordeEnemyState& State(const FFight& Fight, int32 Index = 0) { return Fight.Horde.GetState(Index); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterSkitterTest, "Hordespill.Monstre.SkitterKommerFoerstMenKanLoepesFra", MonsterTest::Flags)
bool FMonsterSkitterTest::RunTest(const FString& Parameters)
{
	using namespace MonsterTest;
	float Reference = 0.f;
	for (const int32 Fps : Rates)
	{
		FFight Fight(3);
		Fight.Horde.AddEnemy(FVector2f(1700.f, 0.f), EHordeKind::Skitter);
		Fight.Horde.AddEnemy(FVector2f(1700.f, 400.f));
		float Time = 0.f;
		float Sideways = 0.f;
		while (Time < 10.f && Distance(Fight) > 100.f)
		{
			Fight.Step(1.f / Fps);
			Time += 1.f / Fps;
			Sideways = FMath::Max(Sideways, FMath::Abs(Fight.Horde.GetPosition(0).Y));
		}
		if (Reference == 0.f) { Reference = Time; }
		AddInfo(FString::Printf(TEXT("SKITTER %d FPS: framme etter %.2f s, %.0f cm til siden"), Fps, Time, Sideways));
		TestTrue(TEXT("Naar fram"), Time < 6.f);
		TestTrue(TEXT("Like fort ved alle bildefrekvenser"), FMath::Abs(Time - Reference) < 0.15f);
		TestTrue(TEXT("Bukter seg"), Sideways > 15.f && Sideways < 400.f);
		TestTrue(TEXT("Horden er langt bak"), Distance(Fight, 1) > 350.f);
	}

	// En flokk bak en spiller som loeper rett fram, henger etter.
	FFight Chase(4);
	Chase.Player = FVector2f(-2500.f, 0.f);
	for (int32 Index = 0; Index < 12; ++Index) { Chase.Horde.AddEnemy(FVector2f(-2900.f, -330.f + 60.f * Index), EHordeKind::Skitter); }
	for (int32 Index = 0; Index < 480; ++Index)
	{
		Chase.Player.X += Hordespill::PlayerSpeed * Frame;
		Chase.Step(Frame);
	}
	TestTrue(TEXT("Kan loepes fra"), Chase.Horde.FindNearest(Chase.Player, 900.f) == INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterThornbackTest, "Hordespill.Monstre.ThornbackStillerSegIVeien", MonsterTest::Flags)
bool FMonsterThornbackTest::RunTest(const FString& Parameters)
{
	using namespace MonsterTest;
	// Spilleren loeper sidelengs forbi. Den skal gaa mot der spilleren er paa vei, ikke bare henge etter.
	FFight Fight(5);
	Fight.Player = FVector2f(0.f, -1500.f);
	Fight.Horde.AddEnemy(FVector2f(900.f, 0.f), EHordeKind::Thornback);
	FFight Lazy(5);
	Lazy.Horde.AddEnemy(FVector2f(900.f, 0.f), EHordeKind::Thornback);
	for (int32 Index = 0; Index < 90; ++Index)
	{
		Fight.Player.Y += Hordespill::PlayerSpeed * Frame;
		Fight.Step(Frame);
		Lazy.Horde.Step(Frame, Fight.Player, true);
	}
	TestTrue(TEXT("Foran spilleren sammenlignet med en som bare jager"), Fight.Horde.GetPosition(0).Y > Lazy.Horde.GetPosition(0).Y + 60.f);

	// Naar fram til en som staar, og stopper ildkulene for dem bak.
	FFight Wall(6);
	Wall.Horde.AddEnemy(FVector2f(700.f, 0.f), EHordeKind::Thornback);
	Wall.Horde.AddEnemy(FVector2f(1000.f, 0.f));
	const FHordeSimHit Hit = Wall.Horde.HitAlongSegment(Center, FVector2f(1500.f, 0.f), Hordespill::FireballRadius, Hordespill::FireballDamage, 320.f);
	TestTrue(TEXT("Tar kula for horden bak, og lever"), Hit.bHit && !Hit.bKilled && State(Wall).Health < State(Wall).MaxHealth && State(Wall, 1).Health == State(Wall, 1).MaxHealth);
	Wall.Run(6.f);
	TestTrue(TEXT("Naar fram"), Wall.WorstTouch >= EnemyKinds::Get(EHordeKind::Thornback).TouchDamage);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterLancerDodgeTest, "Hordespill.Monstre.LancerTrefferDenSomStaarMenIkkeEtStegTilSiden", MonsterTest::Flags)
bool FMonsterLancerDodgeTest::RunTest(const FString& Parameters)
{
	using namespace MonsterTest;
	const float Storm = EnemyKinds::Get(EHordeKind::Lancer).TouchDamage * MonsterRules::LancerStormTouch;
	for (const int32 Fps : Rates)
	{
		for (int32 Direction = 0; Direction < 8; ++Direction)
		{
			const float Angle = UE_TWO_PI * Direction / 8.f;
			const FVector2f Start = FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * 1300.f;
			for (const bool bDodge : { false, true })
			{
				FFight Fight(7);
				Fight.Horde.AddEnemy(Start, EHordeKind::Lancer);
				const float Delta = 1.f / Fps;
				float Aimed = 0.f;
				float Stormed = 0.f;
				float AimDistance = 0.f;
				float Dodged = 0.f;
				FVector2f Side(0.f, 0.f);
				for (float Time = 0.f; Time < 12.f && !FMonsterSim::IsTired(State(Fight)); Time += Delta)
				{
					Fight.Step(Delta);
					if (FMonsterSim::IsAiming(State(Fight)))
					{
						Aimed += Delta;
						AimDistance = Distance(Fight);
					}
					if (FMonsterSim::IsStorming(State(Fight))) { Stormed += Delta; }
					// Reagerer foerst naar den legger i vei, og flytter seg bare 200 cm.
					if (bDodge && FMonsterSim::IsStorming(State(Fight)) && Dodged < 200.f)
					{
						Side = FVector2f(-State(Fight).Aim.Y, State(Fight).Aim.X).GetSafeNormal();
						Fight.Player += Side * (Hordespill::PlayerSpeed * Delta);
						Dodged += Hordespill::PlayerSpeed * Delta;
					}
				}
				TestTrue(TEXT("Stormer og blir sliten"), FMonsterSim::IsTired(State(Fight)));
				TestEqual(TEXT("Sikter i 0,8 s"), Aimed, MonsterRules::LancerAimTime, 0.04f);
				TestTrue(TEXT("Stopper paa avstand"), AimDistance > 450.f && AimDistance < 960.f);
				TestTrue(FString::Printf(TEXT("%s ved %d FPS (%.0f)"), bDodge ? TEXT("Bommer paa den som flytter seg") : TEXT("Treffer den som staar"), Fps, Fight.WorstTouch), bDodge ? Fight.WorstTouch == 0.f : Fight.WorstTouch >= Storm - 0.1f);
				TestTrue(TEXT("Kommer forbi"), Stormed > 0.9f && Stormed < 1.6f);
				TestEqual(TEXT("Vanlig beroering igjen"), State(Fight).TouchScale, 1.f);
				// Sliten: staar stille og taaler mindre.
				const FVector2f Rest = Fight.Horde.GetPosition(0);
				const float Before = State(Fight).Health;
				TestTrue(TEXT("Taaler mindre"), Fight.Horde.HitAlongSegment(Rest, Rest, 1.f, 10.f, 0.f).bHit && FMath::IsNearlyEqual(Before - State(Fight).Health, 10.f * MonsterRules::LancerTiredHurt, 0.01f));
				Fight.Run(0.9f, Fps);
				TestTrue(TEXT("Fortsatt sliten"), FMonsterSim::IsTired(State(Fight)));
				Fight.Run(0.4f, Fps);
				TestFalse(TEXT("Kommer seg igjen"), FMonsterSim::IsTired(State(Fight)));
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterLancerRulesTest, "Hordespill.Monstre.LancerAngriperBareIBildetOgIkkeAlleSamtidig", MonsterTest::Flags)
bool FMonsterLancerRulesTest::RunTest(const FString& Parameters)
{
	using namespace MonsterTest;
	FFight Fight(8);
	for (int32 Index = 0; Index < 24; ++Index)
	{
		const float Angle = UE_TWO_PI * Index / 24.f;
		Fight.Horde.AddEnemy(FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * 1400.f, EHordeKind::Lancer);
	}
	int32 MostAiming = 0;
	int32 Storms = 0;
	float Farthest = 0.f;
	float ShortestGap = 100.f;
	float LastStorm = -100.f;
	TArray<bool> Was;
	Was.Init(false, 24);
	for (int32 FrameIndex = 0; FrameIndex < 60 * 40; ++FrameIndex)
	{
		Fight.Player = FVector2f(FMath::Cos(FrameIndex * 0.007f), FMath::Sin(FrameIndex * 0.007f)) * 900.f;
		Fight.Step(Frame);
		int32 Aiming = 0;
		for (int32 Index = 0; Index < Fight.Horde.Num(); ++Index)
		{
			Aiming += FMonsterSim::IsAiming(State(Fight, Index)) ? 1 : 0;
			const bool bStorm = FMonsterSim::IsStorming(State(Fight, Index));
			if (bStorm && !Was[Index])
			{
				++Storms;
				Farthest = FMath::Max(Farthest, FMonsterSim::SeenDistance(Fight.Horde.GetPosition(Index) - Fight.Player));
				ShortestGap = FMath::Min(ShortestGap, FrameIndex * Frame - LastStorm);
				LastStorm = FrameIndex * Frame;
			}
			Was[Index] = bStorm;
		}
		MostAiming = FMath::Max(MostAiming, Aiming);
	}
	AddInfo(FString::Printf(TEXT("LANCER: %d stormer paa 40 s fra 24, minst %.2f s mellom, lengst unna %.0f"), Storms, ShortestGap, Farthest));
	TestTrue(TEXT("Hoeyst to sikter"), MostAiming <= MonsterRules::LancerMaxAiming);
	TestTrue(TEXT("Aldri to paa likt"), ShortestGap > 0.5f);
	TestTrue(TEXT("Alle faar ikke staa og vente"), Storms > 40);
	// Spilleren rekker 160 cm i laasetiden.
	TestTrue(TEXT("Aldri fra utenfor bildet"), Farthest < MonsterRules::LancerGiveUp + 250.f);

	// Loeper spilleren sin vei mens den sikter, gir den opp.
	FFight Away(9);
	Away.Horde.AddEnemy(FVector2f(940.f, 0.f), EHordeKind::Lancer);
	while (!FMonsterSim::IsAiming(State(Away))) { Away.Step(Frame); }
	bool bStormed = false;
	for (int32 Index = 0; Index < 90; ++Index)
	{
		Away.Player.Y += 1500.f * Frame;
		Away.Step(Frame);
		bStormed |= FMonsterSim::IsStorming(State(Away));
	}
	TestFalse(TEXT("Stormer ikke etter en som er borte"), bStormed);

	// Veggen stopper den.
	FFight Wall(10);
	Wall.Player = FVector2f(2900.f, 0.f);
	Wall.Horde.AddEnemy(FVector2f(2100.f, 0.f), EHordeKind::Lancer);
	float Stormed = 0.f;
	for (int32 Index = 0; Index < 600 && !FMonsterSim::IsTired(State(Wall)); ++Index)
	{
		Wall.Step(Frame);
		if (FMonsterSim::IsStorming(State(Wall))) { Stormed += Frame; }
	}
	TestTrue(TEXT("Blir sliten ved veggen"), FMonsterSim::IsTired(State(Wall)) && Stormed < 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterRootTest, "Hordespill.Monstre.RoetterStopperStormOgLading", MonsterTest::Flags)
bool FMonsterRootTest::RunTest(const FString& Parameters)
{
	using namespace MonsterTest;
	for (const bool bWhileStorming : { false, true })
	{
		FFight Fight(11);
		Fight.Horde.AddEnemy(FVector2f(800.f, 0.f), EHordeKind::Lancer);
		while (!FMonsterSim::IsAiming(State(Fight))) { Fight.Step(Frame); }
		Fight.Run(bWhileStorming ? 1.f : 0.5f);
		TestTrue(TEXT("Testen treffer rett oeyeblikk"), FMonsterSim::IsStorming(State(Fight)) == bWhileStorming);
		Fight.Horde.ApplyEffect(0, EHordeEffect::Rooted);
		const FVector2f Held = Fight.Horde.GetPosition(0);
		bool bCalm = true;
		while (Fight.Horde.GetEffects(0).Root > 0.1f)
		{
			Fight.Step(Frame);
			bCalm &= !FMonsterSim::IsAiming(State(Fight)) && !FMonsterSim::IsStorming(State(Fight)) && State(Fight).TouchScale == 1.f;
		}
		TestTrue(TEXT("Verken sikter eller stormer"), bCalm);
		TestTrue(TEXT("Staar fast"), (Fight.Horde.GetPosition(0) - Held).Size() < 1.f);
		Fight.Run(4.f);
		TestTrue(TEXT("Kommer i gang igjen"), Fight.WorstTouch > 0.f);
	}

	FFight Wisp(12);
	Wisp.Horde.AddEnemy(FVector2f(700.f, 0.f), EHordeKind::Lampwisp);
	while (FMonsterSim::GetCharge(State(Wisp)) < 0.3f) { Wisp.Step(Frame); }
	Wisp.Horde.ApplyEffect(0, EHordeEffect::Rooted);
	while (Wisp.Horde.GetEffects(0).Root > 0.05f) { Wisp.Step(Frame); }
	TestEqual(TEXT("Skyter ikke mens den holdes fast"), Wisp.NewOrbs, 0);
	Wisp.Run(1.f);
	TestEqual(TEXT("Skyter etterpaa"), Wisp.NewOrbs, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterWispTest, "Hordespill.Monstre.LampwispHolderAvstandOgSkyterLiktVedAlleBildefrekvenser", MonsterTest::Flags)
bool FMonsterWispTest::RunTest(const FString& Parameters)
{
	using namespace MonsterTest;
	int32 Reference = 0;
	for (const int32 Fps : Rates)
	{
		FFight Fight(13);
		for (int32 Index = 0; Index < 6; ++Index) { Fight.Horde.AddEnemy(FVector2f(300.f + 200.f * Index, 700.f), EHordeKind::Lampwisp); }
		Fight.Run(10.f, Fps);
		Fight.NewOrbs = 0;
		float Nearest = 10000.f;
		float Farthest = 0.f;
		float Moved = 0.f;
		for (int32 Index = 0; Index < 30 * Fps; ++Index)
		{
			const FVector2f Before = Fight.Horde.GetPosition(0);
			Fight.Step(1.f / Fps);
			Moved += (Fight.Horde.GetPosition(0) - Before).Size();
			for (int32 Enemy = 0; Enemy < 6; ++Enemy)
			{
				const float Seen = FMonsterSim::SeenDistance(Fight.Horde.GetPosition(Enemy) - Fight.Player);
				Nearest = FMath::Min(Nearest, Seen);
				Farthest = FMath::Max(Farthest, Seen);
			}
		}
		if (Reference == 0) { Reference = Fight.NewOrbs; }
		AddInfo(FString::Printf(TEXT("LAMPWISP %d FPS: %d kuler paa 30 s fra seks, avstand %.0f-%.0f, %.0f cm/s"), Fps, Fight.NewOrbs, Nearest, Farthest, Moved / 30.f));
		TestTrue(TEXT("Holder avstand"), Nearest > MonsterRules::WispNear - 60.f && Farthest < MonsterRules::WispFar + 60.f);
		TestTrue(TEXT("Kretser"), Moved / 30.f > 60.f);
		TestTrue(TEXT("En kule hvert tredje sekund"), FMath::Abs(Fight.NewOrbs - 60) <= 6);
		TestTrue(TEXT("Lik takt ved alle bildefrekvenser"), FMath::Abs(Fight.NewOrbs - Reference) <= 2);
		TestTrue(TEXT("Treffer den som staar stille"), Fight.OrbHits > 40);
	}

	// Kula er langsom nok til aa gaas unna i siste liten.
	FFight Dodge(14);
	Dodge.Horde.AddEnemy(FVector2f(700.f, 0.f), EHordeKind::Lampwisp);
	while (Dodge.NewOrbs == 0) { Dodge.Step(Frame); }
	while (Dodge.Shots.GetShots().Num() > 0 && (Dodge.Shots.GetShots()[0].Position - Dodge.Player).Size() > 200.f) { Dodge.Step(Frame); }
	const FVector2f Along = Dodge.Shots.GetShots()[0].Velocity / MonsterRules::OrbSpeed;
	for (int32 Index = 0; Index < 15; ++Index)
	{
		Dodge.Player += FVector2f(-Along.Y, Along.X) * (Hordespill::PlayerSpeed * Frame);
		Dodge.Step(Frame);
	}
	Dodge.Run(1.f);
	TestEqual(TEXT("Kan gaas unna"), Dodge.OrbHits, 0);

	// Utenfor bildet er den stille.
	FFight Away(15);
	Away.Horde.AddEnemy(FVector2f(2500.f, 0.f), EHordeKind::Lampwisp);
	Away.Player = FVector2f(-2500.f, 0.f);
	Away.Run(5.f);
	TestEqual(TEXT("Skyter ikke utenfor bildet"), Away.NewOrbs, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterWispWallTest, "Hordespill.Monstre.LampwispBlirIkkeStaaendeIHjoernet", MonsterTest::Flags)
bool FMonsterWispWallTest::RunTest(const FString& Parameters)
{
	using namespace MonsterTest;
	for (const FVector2f& Player : { FVector2f(2400.f, 2400.f), FVector2f(-2900.f, 2900.f), FVector2f(2900.f, 0.f), FVector2f(0.f, -2300.f) })
	{
		FFight Fight(16);
		Fight.Player = Player;
		// Innerst i hjoernet eller langs veggen, bak spilleren.
		const FVector2f Outward(Player.X > 100.f ? 1.f : Player.X < -100.f ? -1.f : 0.f, Player.Y > 100.f ? 1.f : Player.Y < -100.f ? -1.f : 0.f);
		Fight.Horde.AddEnemy(Player + Outward * 500.f, EHordeKind::Lampwisp);
		int32 Turns = 0;
		float Travel = 0.f;
		bool bInside = true;
		FVector2f LastStep(0.f, 0.f);
		FVector2f Before = Fight.Horde.GetPosition(0);
		for (int32 Index = 0; Index < 40; ++Index)
		{
			Fight.Run(0.5f);
			const FVector2f Step = Fight.Horde.GetPosition(0) - Before;
			Before = Fight.Horde.GetPosition(0);
			Travel += Step.Size();
			if (Step.X * LastStep.X + Step.Y * LastStep.Y < 0.f) { ++Turns; }
			LastStep = Step;
			bInside &= FMath::Abs(Before.X) < Hordespill::ArenaHalfSize - 90.f || Index < 6;
			bInside &= FMath::Abs(Before.Y) < Hordespill::ArenaHalfSize - 90.f || Index < 6;
		}
		AddInfo(FString::Printf(TEXT("LAMPWISP ved (%.0f, %.0f): %.0f cm paa 20 s, snudde %d ganger, avstand %.0f"), Player.X, Player.Y, Travel, Turns, Distance(Fight)));
		TestTrue(TEXT("Holder seg unna veggen"), bInside);
		TestTrue(TEXT("Er i bevegelse"), Travel > 1500.f);
		TestTrue(TEXT("Rister ikke fram og tilbake"), Turns <= 8);
		TestTrue(TEXT("Finner tilbake til avstanden"), Distance(Fight) > 380.f && Distance(Fight) < 950.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterEffectsTest, "Hordespill.Monstre.AlleElementerVirkerPaaAlleMonstre", MonsterTest::Flags)
bool FMonsterEffectsTest::RunTest(const FString& Parameters)
{
	using namespace MonsterTest;
	for (const EHordeKind Kind : Monsters)
	{
		const FHordeKindStats& Stats = EnemyKinds::Get(Kind);
		FFight Burn(17);
		Burn.Horde.AddEnemy(FVector2f(800.f, 0.f), Kind);
		Burn.Horde.ApplyEffect(0, EHordeEffect::Burning);
		Burn.Run(ElementEffects::BurnTime + 0.2f);
		const float Burned = ElementEffects::BurnPerSecond * ElementEffects::BurnTime;
		if (Stats.Health > Burned) { TestEqual(TEXT("Brenner"), State(Burn).Health, Stats.Health - Burned, 0.1f); }
		else { TestEqual(TEXT("Brenner opp"), Burn.Horde.GetAliveCount(), 0); }

		FFight Charge(18);
		Charge.Horde.AddEnemy(FVector2f(800.f, 0.f), Kind);
		for (int32 Hit = 0; Hit < ElementEffects::MaxCharges; ++Hit) { Charge.Horde.ApplyEffect(0, EHordeEffect::Resonance); }
		Charge.Horde.AddEnemy(FVector2f(1000.f, 0.f));
		Charge.Step(Frame);
		TestTrue(TEXT("Sjokkboelgen gaar ut fra den"), State(Charge, 1).Health < Hordespill::EnemyHealth);

		FFight Root(19);
		Root.Horde.AddEnemy(FVector2f(800.f, 0.f), Kind);
		Root.Run(0.5f);
		Root.Horde.ApplyEffect(0, EHordeEffect::Rooted);
		const FVector2f Held = Root.Horde.GetPosition(0);
		Root.Run(ElementEffects::RootTime * Stats.RootScale - 0.1f);
		TestTrue(TEXT("Holdes fast"), (Root.Horde.GetPosition(0) - Held).Size() < 1.f);
		Root.Horde.HitAlongSegment(Root.Player, Held, 10.f, 10000.f, 0.f);
		TestTrue(TEXT("Blir en blomst"), Root.Horde.GetDeaths().Num() == 1 && Root.Horde.GetDeaths()[0].bFlower);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterRunOverTest, "Hordespill.Monstre.SlipperStyringenNaarRundenErOver", MonsterTest::Flags)
bool FMonsterRunOverTest::RunTest(const FString& Parameters)
{
	using namespace MonsterTest;
	FFight Fight(20);
	Fight.Horde.SetPopulation(300, Fight.Player, true);
	Fight.Horde.AddEnemy(FVector2f(1000.f, 1000.f), EHordeKind::Bellwether);
	const int32 Boss = Fight.Horde.Num() - 1;
	Fight.Horde.EditState(Boss).bDriven = true;
	Fight.Horde.EditState(Boss).Mode = 3;
	Fight.Run(6.f);
	Fight.NewOrbs = 0;
	Fight.Step(Frame, false);
	bool bFree = true;
	for (int32 Index = 0; Index < Fight.Horde.Num(); ++Index)
	{
		const FHordeEnemyState& One = State(Fight, Index);
		if (EnemyKinds::IsBoss(One.Kind)) { TestTrue(TEXT("Roerer ikke bossene"), One.bDriven && One.Mode == 3); continue; }
		bFree &= !One.bDriven && !One.bThroughPlayer && One.TouchScale == 1.f && One.HurtScale == 1.f && One.Mode == 0;
	}
	TestTrue(TEXT("Alt er sluppet"), bFree);
	for (int32 Index = 0; Index < 300; ++Index) { Fight.Step(Frame, false); }
	TestEqual(TEXT("Ingen nye kuler"), Fight.NewOrbs, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterSpawnTest, "Hordespill.Monstre.DukkerOppEtterTurOgErAlltidIMindretall", MonsterTest::Flags)
bool FMonsterSpawnTest::RunTest(const FString& Parameters)
{
	using namespace MonsterTest;
	const float Expected[] = { 40.f, 75.f, 105.f, 140.f };
	for (const int32 Fps : { 30, 144 })
	{
		FHordeSim Sim(21);
		float First[EnemyKinds::Num] = {};
		int32 FirstGroup[EnemyKinds::Num] = {};
		int32 Total[EnemyKinds::Num] = {};
		int32 AllSpawned = 0;
		bool bFollowsCurve = true;
		for (int32 Index = 1; Index <= 480 * Fps; ++Index)
		{
			const float Time = static_cast<float>(Index) / Fps;
			Sim.UpdateSpawning(Time, Center);
			for (int32 Enemy = 0; Enemy < Sim.Num(); ++Enemy)
			{
				const int32 Kind = static_cast<int32>(Sim.GetState(Enemy).Kind);
				if (First[Kind] == 0.f) { First[Kind] = Time; FirstGroup[Kind] = Sim.GetAliveCount(Sim.GetState(Enemy).Kind); }
				++Total[Kind];
				++AllSpawned;
			}
			// Alle doer med en gang, saa taket ikke styrer. Etter en gruppe venter den vanlige stroemmen til kurven er innhentet.
			const int32 Ahead = AllSpawned - FHordeSim::SpawnedByTime(Time);
			bFollowsCurve &= Ahead >= -1 && Ahead <= 32;
			Sim.SetPopulation(0, Center);
			Sim.Step(0.0001f, Center, true);
			if (Index == 150 * Fps || Index == 300 * Fps || Index == 480 * Fps)
			{
				AddInfo(FString::Printf(TEXT("SPAWN %d FPS %.0f s: %d Gloamling, %d Skitter, %d Thornback, %d Lancer, %d Lampwisp"), Fps, Time, Total[0], Total[1], Total[2], Total[3], Total[4]));
				TestTrue(TEXT("Klart flest Gloamling"), Total[0] > AllSpawned * 3 / 4);
			}
		}
		TestTrue(TEXT("Foelger spawnkurven"), bFollowsCurve);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const int32 Kind = static_cast<int32>(Monsters[Index]);
			TestEqual(TEXT("Dukker opp til rett tid"), First[Kind], Expected[Index], 0.1f);
			TestTrue(TEXT("Foerste gang som en gruppe"), FirstGroup[Kind] >= 2);
			TestTrue(TEXT("Kommer jevnlig"), Total[Kind] > 30);
		}
		TestEqual(TEXT("Skitter kommer i flokk"), FirstGroup[static_cast<int32>(EHordeKind::Skitter)], 12);
		TestTrue(TEXT("Ingen bosser"), Total[5] == 0 && Total[6] == 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterSpawnRulesTest, "Hordespill.Monstre.DempetStroemOgTak", MonsterTest::Flags)
bool FMonsterSpawnRulesTest::RunTest(const FString& Parameters)
{
	using namespace MonsterTest;
	auto Play = [](FHordeSim& Sim, float From, float To)
	{
		for (float Time = From; Time < To; Time += Frame) { Sim.UpdateSpawning(Time, Center); }
		return Sim.GetAliveCount();
	};
	FHordeSim Sim(22);
	const int32 Before = Play(Sim, 0.f, 60.f);
	Sim.SetSpawnScale(0.f);
	TestEqual(TEXT("Pause slipper ingen inn"), Play(Sim, 60.f, 100.f), Before);
	TestEqual(TEXT("Heller ikke nye monstre"), Sim.GetAliveCount(EHordeKind::Thornback), 0);
	Sim.SetSpawnScale(0.25f);
	const int32 Quarter = Play(Sim, 100.f, 130.f) - Before;
	const int32 Full = FHordeSim::SpawnedByTime(130.f) - FHordeSim::SpawnedByTime(100.f);
	TestTrue(FString::Printf(TEXT("En fjerdedel (%d av %d)"), Quarter, Full), FMath::Abs(Quarter - Full / 4) <= 14);
	Sim.SetSpawnScale(1.f);
	const int32 After = Play(Sim, 130.f, 131.f);
	TestTrue(TEXT("Ingen flom etterpaa"), After - Before - Quarter < 20);
	Sim.SetSpawnScale(0.f);
	Sim.Reset(22);
	TestEqual(TEXT("Ny runde har vanlig stroem"), Sim.GetSpawnScale(), 1.f);

	// Ingen drepes: hver type stopper paa taket sitt, og horden fylles med Gloamling.
	const int32 Everyone = Play(Sim, 0.f, 600.f);
	TestTrue(FString::Printf(TEXT("Taket for horden holder (%d)"), Everyone), Everyone >= 1500 && Everyone <= 1540);
	for (const EHordeKind Kind : Monsters) { TestTrue(TEXT("Taket per type holder"), Sim.GetAliveCount(Kind) <= EnemyKinds::Get(Kind).MaxAlive); }
	TestTrue(TEXT("Klart flest Gloamling"), Sim.GetAliveCount(EHordeKind::Gloamling) > Everyone * 3 / 4);

	// Fast bestand: bare Gloamling, eller en blanding for ytelsestesten.
	FHordeSim Fixed(23);
	Fixed.SetPopulation(500, Center);
	TestEqual(TEXT("Vanlig bestand er bare Gloamling"), Fixed.GetAliveCount(EHordeKind::Gloamling), 500);
	Fixed.Reset(23);
	Fixed.SetPopulation(500, Center, true);
	TestEqual(TEXT("Blandet bestand har rett antall"), Fixed.GetAliveCount(), 500);
	for (const EHordeKind Kind : Monsters) { TestTrue(TEXT("Alle monstrene er med"), Fixed.GetAliveCount(Kind) >= 8); }
	TestTrue(TEXT("Ogsaa her flest Gloamling"), Fixed.GetAliveCount(EHordeKind::Gloamling) > 375);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterExpTest, "Hordespill.Monstre.StorExpDelesOpp", MonsterTest::Flags)
bool FMonsterExpTest::RunTest(const FString& Parameters)
{
	for (const int32 Value : { 1, 3, 8, 60 })
	{
		FPickupSim Pickups;
		Pickups.DropSplit(EPickupType::Exp, FVector2f(0.f, 0.f), Value, 40.f);
		int32 Sum = 0;
		int32 Smallest = Value;
		int32 Largest = 0;
		for (const FPickup& Item : Pickups.GetItems())
		{
			Sum += Item.Value;
			Smallest = FMath::Min(Smallest, Item.Value);
			Largest = FMath::Max(Largest, Item.Value);
		}
		TestEqual(TEXT("Ingenting tapes"), Sum, Value);
		TestEqual(TEXT("Hoeyst fem biter"), Pickups.Num(), FMath::Min(Value, FPickupSim::MaxSplit));
		TestTrue(TEXT("Jevnt fordelt"), Largest - Smallest <= 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMonsterStressTest, "Hordespill.Monstre.FullBlandetHordeErStabilOgRask", MonsterTest::Flags)
bool FMonsterStressTest::RunTest(const FString& Parameters)
{
	using namespace MonsterTest;
	// Raskeste av mange runder, annenhver gang, saa andre programmer forstyrrer minst mulig.
	FFight Fights[2] = { FFight(24), FFight(24) };
	double Best[2] = { 1000.0, 1000.0 };
	for (int32 Mixed = 0; Mixed < 2; ++Mixed)
	{
		Fights[Mixed].Horde.SetPopulation(1500, Center, Mixed == 1);
		Fights[Mixed].Run(4.f);
	}
	const int32 Large = Fights[1].Horde.GetAliveCount(EHordeKind::Thornback) + Fights[1].Horde.GetAliveCount(EHordeKind::Lancer);
	for (int32 Round = 0; Round < 24; ++Round)
	{
		const double Start = FPlatformTime::Seconds();
		Fights[Round % 2].Run(0.5f);
		Best[Round % 2] = FMath::Min(Best[Round % 2], (FPlatformTime::Seconds() - Start) * 1000.0 / 30.0);
	}
	AddInfo(FString::Printf(TEXT("YTELSE 1500: %.3f ms per bilde med bare Gloamling, %.3f ms blandet med %d store (%.0f %% mer)"), Best[0], Best[1], Large, (Best[1] / Best[0] - 1.0) * 100.0));
	TestEqual(TEXT("Alle de store er med"), Large, 48);
	// Maalet er 25 %. Romslig her, for maalingen svinger.
	TestTrue(TEXT("Blandet horde er omtrent like rask"), Best[1] < Best[0] * 1.6 + 0.1);

	FFight Fight(25);
	FRandomStream Random(6);
	bool bValid = true;
	for (int32 Index = 0; Index < 900; ++Index)
	{
		const float Delta = Index % 60 == 0 ? 1.f : static_cast<float>(Random.FRandRange(0.002, 0.04));
		Fight.Player = FVector2f(FMath::Cos(Index * 0.01f), FMath::Sin(Index * 0.013f)) * 2900.f;
		Fight.Horde.SetPopulation(1500, Fight.Player, true);
		if (Index % 8 == 0)
		{
			TBitArray<> Struck(false, FHordeSim::MaxSlots);
			const EHordeEffect Effect = Index % 3 == 0 ? EHordeEffect::Burning : Index % 3 == 1 ? EHordeEffect::Resonance : EHordeEffect::Rooted;
			Fight.Horde.HitInCircle(Fight.Player, 700.f, 9.f, 500.f, Effect, Struck, [](const FHordeSimHit&) {});
		}
		Fight.Step(Delta);
		for (int32 Enemy = 0; Enemy < Fight.Horde.Num(); ++Enemy)
		{
			const FVector2f Position = Fight.Horde.GetPosition(Enemy);
			const float Limit = Hordespill::ArenaHalfSize - Fight.Horde.GetRadius(Enemy) + 0.1f;
			// Skrevet slik at NaN ogsaa gir false.
			bValid &= FMath::Abs(Position.X) <= Limit && FMath::Abs(Position.Y) <= Limit;
		}
	}
	TestTrue(TEXT("Alle har gyldig posisjon"), bValid);
	TestTrue(TEXT("Mange ble drept"), Fight.Horde.GetKillCount() > 300);
	return true;
}

#endif
