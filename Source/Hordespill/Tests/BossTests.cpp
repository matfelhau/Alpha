#include "../Fiender/BossSim.h"
#include "../Fiender/EnemyShotSim.h"
#include "../HordeSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace BossTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Samme rekkefoelge som i AHordeManager: hjernen, horden, kulene, beroering. */
	struct FArena
	{
		FHordeSim Sim;
		FEnemyShotSim Shots;
		FBossSim Boss;
		FVector2f Player = FVector2f(0.f, 0.f);
		FVector2f PlayerVelocity = FVector2f(0.f, 0.f);
		float RunTime = 0.f;
		float Protection = 0.f;
		int32 TouchHits = 0;
		int32 RingHits = 0;
		int32 OrbHits = 0;
		float Taken = 0.f;
		int32 MostShots = 0;

		FArena(EHordeKind Kind, float Seconds, int32 Seed = 1) : Sim(Seed), Boss(Seed) { Boss.Force(Kind, Seconds); }

		bool Hurt(float Damage)
		{
			if (Protection > 0.f || Damage <= 0.f) { return false; }
			Protection = 0.5f;
			Taken += Damage;
			return true;
		}

		void Step(float Dt)
		{
			RunTime += Dt;
			Protection = FMath::Max(0.f, Protection - Dt);
			Player += PlayerVelocity * Dt;
			constexpr float Limit = Hordespill::ArenaHalfSize - Hordespill::PlayerRadius;
			Player.X = FMath::Clamp(Player.X, -Limit, Limit);
			Player.Y = FMath::Clamp(Player.Y, -Limit, Limit);
			Boss.Step(Dt, RunTime, Player, true, Sim, Shots, [this](float Damage, const FVector2f&)
			{
				if (!Hurt(Damage)) { return false; }
				++RingHits;
				return true;
			});
			Sim.Step(Dt, Player, true);
			Shots.Step(Dt, Player, true, [this](const FEnemyShot& Shot)
			{
				if (Hurt(Shot.Damage)) { ++OrbHits; }
				return true;
			});
			const int32 Toucher = Sim.FindTouching(Player);
			if (Toucher != INDEX_NONE && Hurt(Sim.GetTouchDamage(Toucher))) { ++TouchHits; }
			Boss.Observe(Sim);
			MostShots = FMath::Max(MostShots, Shots.GetShots().Num());
		}

		int32 FindBoss() const
		{
			for (int32 Index = 0; Index < Sim.Num(); ++Index) { if (Sim.IsAlive(Index) && EnemyKinds::IsBoss(Sim.GetState(Index).Kind)) { return Index; } }
			return INDEX_NONE;
		}

		int32 CountBosses() const { return Sim.GetAliveCount(EHordeKind::Bellwether) + Sim.GetAliveCount(EHordeKind::MotherLantern); }

		void SetHealth(float Fraction)
		{
			const int32 Index = FindBoss();
			if (Index != INDEX_NONE) { Sim.EditState(Index).Health = Sim.GetState(Index).MaxHealth * Fraction; }
		}

		void KillBoss()
		{
			const int32 Index = FindBoss();
			if (Index != INDEX_NONE) { Sim.Trample(Sim.GetPosition(Index), 1.f, 1.e9f, 0.f, INDEX_NONE); }
		}

		/** Dreper bosser til den samme kommer igjen for saa mange ganger siden. */
		void SkipToRound(int32 Round)
		{
			const EHordeKind Kind = Boss.GetView().Kind;
			for (int32 Try = 0; Try < 100000 && (Boss.GetView().Kind != Kind || Boss.GetView().Round < Round); ++Try)
			{
				if (Boss.GetView().IsActive()) { KillBoss(); }
				else { RunTime += 1.f; }
				Step(0.05f);
			}
		}

		bool RunUntil(EBossMove Move, float Dt, float Seconds)
		{
			for (float Time = 0.f; Time < Seconds; Time += Dt)
			{
				if (Boss.GetView().Move == Move) { return true; }
				Step(Dt);
			}
			return false;
		}
	};

	FVector2f Direction(float Angle) { return FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)); }

	/** Sekunder til noe treffer hvis spilleren holder denne farten. Ser bare det som er tegnet paa skjermen. */
	float TimeToHit(const FArena& Arena, const FVector2f& Velocity, float Horizon)
	{
		constexpr float Tick = 0.05f;
		constexpr float Limit = Hordespill::ArenaHalfSize - Hordespill::PlayerRadius;
		const FBossView& View = Arena.Boss.GetView();
		const int32 BossIndex = Arena.FindBoss();
		for (float Time = Tick; Time <= Horizon; Time += Tick)
		{
			FVector2f Place = Arena.Player + Velocity * Time;
			Place.X = FMath::Clamp(Place.X, -Limit, Limit);
			Place.Y = FMath::Clamp(Place.Y, -Limit, Limit);
			for (const FEnemyShot& Shot : Arena.Shots.GetShots())
			{
				const float Reach = Shot.Radius + Hordespill::PlayerRadius + 8.f;
				if (FVector2f::DistSquared(Shot.Position + Shot.Velocity * Time, Place) < Reach * Reach) { return Time; }
			}
			for (const FBossRing& Ring : Arena.Boss.GetRings())
			{
				if (Ring.bSpent || Time < Ring.Delay) { continue; }
				const FVector2f Offset = Place - Ring.Center;
				const float Radius = Ring.Radius + Ring.Speed * (Time - Ring.Delay);
				if (Radius < FBossRing::MaxRadius && FMath::Abs(Offset.Size() - Radius) < 75.f && !Ring.IsGap(FMath::Atan2(Offset.Y, Offset.X))) { return Time; }
			}
			if (View.Move == EBossMove::Toll)
			{
				// Aapningene er tegnet paa bakken foer ringen kommer.
				FBossRing Ring;
				Ring.GapAngle = View.Angle;
				const FVector2f Offset = Place - View.Position;
				const float Radius = FBossRing::StartRadius + BossTuning::RingSpeed * (Time - (View.Length - View.Time));
				if (Radius > FBossRing::StartRadius && FMath::Abs(Offset.Size() - Radius) < 90.f && !Ring.IsGap(FMath::Atan2(Offset.Y, Offset.X))) { return Time; }
			}
			const bool bLane = View.Move == EBossMove::Charge || (View.Move == EBossMove::Aim && View.bLocked);
			if (bLane)
			{
				// Der den er naa, pluss det den rekker.
				const float Moved = FMath::Max(0.f, Time - (View.Move == EBossMove::Aim ? View.Length - View.Time : 0.f)) * BossTuning::ChargeSpeed;
				const FVector2f Ram = View.Position + View.LaneDirection * FMath::Min(Moved, View.LaneLength - (View.Position - View.LaneStart).Size());
				if (FVector2f::DistSquared(Ram, Place) < 275.f * 275.f) { return Time; }
				continue;
			}
			if (BossIndex != INDEX_NONE && FVector2f::DistSquared(Arena.Sim.GetPosition(BossIndex), Place) < 320.f * 320.f) { return Time; }
			for (int32 Index = 0; Index < Arena.Sim.Num(); ++Index)
			{
				if (Index == BossIndex || !Arena.Sim.IsAlive(Index)) { continue; }
				const float Reach = Arena.Sim.GetRadius(Index) + Hordespill::PlayerRadius + 20.f;
				if (FVector2f::DistSquared(Arena.Sim.GetPosition(Index) + Arena.Sim.GetVelocity(Index) * Time, Place) < Reach * Reach) { return Time; }
			}
		}
		return Horizon;
	}

	/** En enkel spiller: velger retning ti ganger i sekundet, og gaar den veien det er lengst til noe treffer. */
	void Dodge(FArena& Arena)
	{
		constexpr float Horizon = 1.6f;
		const FBossView& View = Arena.Boss.GetView();
		FVector2f Best(0.f, 0.f);
		float BestScore = -1.e9f;
		for (int32 Way = 0; Way <= 16; ++Way)
		{
			const FVector2f Velocity = Way == 0 ? FVector2f(0.f, 0.f) : Direction(UE_TWO_PI * static_cast<float>(Way) / 16.f) * Hordespill::PlayerSpeed;
			const FVector2f After = Arena.Player + Velocity * 0.5f;
			float Score = 10.f * TimeToHit(Arena, Velocity, Horizon);
			// Ellers et stykke fra bossen og ikke inntil kanten.
			if (View.IsActive()) { Score -= FMath::Abs((After - View.Position).Size() - 650.f) / 400.f; }
			Score -= FMath::Max(0.f, FMath::Max(FMath::Abs(After.X), FMath::Abs(After.Y)) - 2000.f) / 300.f;
			if (Way == 0) { Score += 0.2f; }
			if (Score > BestScore)
			{
				BestScore = Score;
				Best = Velocity;
			}
		}
		Arena.PlayerVelocity = Best;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossChargeTest, "Hordespill.Boss.StormingenTrefferBareDenSomStaarStille", BossTest::Flags)
bool FBossChargeTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	for (const float Fps : { 30.f, 60.f, 144.f, 500.f })
	{
		for (const bool bSidestep : { false, true })
		{
			FArena Arena(EHordeKind::Bellwether, 0.f);
			TestTrue(TEXT("Sikter"), Arena.RunUntil(EBossMove::Aim, 1.f / Fps, 15.f));
			TestEqual(TEXT("Ingen skade foer varselet"), Arena.Taken, 0.f);
			bool bWarned = false;
			while (Arena.Boss.GetView().Move == EBossMove::Aim)
			{
				bWarned |= Arena.Boss.GetView().bLocked;
				// Reagerer foerst naar retningen er laast.
				if (bSidestep && Arena.Boss.GetView().bLocked)
				{
					const FVector2f Lane = Arena.Boss.GetView().LaneDirection;
					Arena.PlayerVelocity = FVector2f(-Lane.Y, Lane.X) * Hordespill::PlayerSpeed;
				}
				Arena.Step(1.f / Fps);
			}
			const float Start = Arena.RunTime;
			while (Arena.Boss.GetView().Move == EBossMove::Charge) { Arena.Step(1.f / Fps); }
			TestTrue(TEXT("Viser at retningen er laast"), bWarned);
			TestEqual(FString::Printf(TEXT("Treff ved %.0f FPS, sidesteg %d"), Fps, bSidestep ? 1 : 0), Arena.TouchHits, bSidestep ? 0 : 1);
			const float Length = (Arena.Boss.GetView().Position - Arena.Boss.GetView().LaneStart).Size();
			TestTrue(FString::Printf(TEXT("Stormer langt nok (%.0f cm paa %.2f s)"), Length, Arena.RunTime - Start), Length > 1250.f && Length < 1500.f);
			TestTrue(TEXT("Er utslitt etterpaa"), Arena.Boss.GetView().Move == EBossMove::Pant);
			TestEqual(TEXT("Ufarlig naar den er utslitt"), Arena.Sim.GetTouchDamage(Arena.FindBoss()), 0.f);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossTrampleTest, "Hordespill.Boss.StormingenTarHorden", BossTest::Flags)
bool FBossTrampleTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	int32 Reference = 0;
	for (const float Fps : { 300.f, 30.f, 60.f })
	{
		FArena Arena(EHordeKind::Bellwether, 0.f);
		Arena.RunUntil(EBossMove::Aim, 1.f / Fps, 15.f);
		while (!Arena.Boss.GetView().bLocked) { Arena.Step(1.f / Fps); }
		const FBossView Before = Arena.Boss.GetView();
		const FVector2f Side(-Before.LaneDirection.Y, Before.LaneDirection.X);
		int32 InLane = 0;
		for (int32 Row = 0; Row < 8; ++Row)
		{
			for (int32 Column = -4; Column <= 4; ++Column)
			{
				Arena.Sim.AddEnemy(Before.LaneStart + Before.LaneDirection * (420.f + 110.f * static_cast<float>(Row)) + Side * (110.f * static_cast<float>(Column)), Row == 3 ? EHordeKind::Skitter : EHordeKind::Gloamling);
				if (FMath::Abs(Column) <= 1) { ++InLane; }
			}
		}
		const int32 Boss = Arena.FindBoss();
		const float Health = Arena.Sim.GetState(Boss).Health;
		while (Arena.Boss.GetView().Move != EBossMove::Pant) { Arena.Step(1.f / Fps); }
		const int32 Kills = Arena.Sim.GetKillCount();
		if (Reference == 0) { Reference = Kills; }
		AddInfo(FString::Printf(TEXT("STORMING %.0f FPS: %d drept av %d i veien"), Fps, Kills, InLane));
		TestTrue(TEXT("Tar alle i veien"), Kills >= InLane);
		TestTrue(TEXT("Tar ikke hele horden"), Kills < 8 * 8);
		TestTrue(TEXT("Omtrent likt ved alle bildefrekvenser"), FMath::Abs(Kills - Reference) <= 6);
		TestEqual(TEXT("Skader ikke seg selv"), Arena.Sim.GetState(Arena.FindBoss()).Health, Health);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossEdgeTest, "Hordespill.Boss.KantenStopperStormingen", BossTest::Flags)
bool FBossEdgeTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	FArena Arena(EHordeKind::Bellwether, 0.f);
	Arena.Player = FVector2f(2800.f, 0.f);
	Arena.RunUntil(EBossMove::Aim, 1.f / 60.f, 15.f);
	Arena.SetHealth(0.4f);
	TestTrue(TEXT("Stormer"), Arena.RunUntil(EBossMove::Charge, 1.f / 60.f, 5.f));
	while (Arena.Boss.GetView().Move == EBossMove::Charge) { Arena.Step(1.f / 60.f); }
	const FBossView& View = Arena.Boss.GetView();
	TestTrue(TEXT("Er lenge utslitt og stormer ikke igjen"), View.Move == EBossMove::Pant && View.Length == BossTuning::StunTime);
	TestTrue(TEXT("Er inne i arenaen"), FMath::Max(FMath::Abs(View.Position.X), FMath::Abs(View.Position.Y)) <= Hordespill::ArenaHalfSize - 189.f);

	// Midt i arenaen kommer det to paa rad under halvt liv.
	FArena Open(EHordeKind::Bellwether, 0.f);
	Open.RunUntil(EBossMove::Walk, 1.f / 60.f, 10.f);
	Open.SetHealth(0.4f);
	Open.RunUntil(EBossMove::Charge, 1.f / 60.f, 15.f);
	while (Open.Boss.GetView().Move == EBossMove::Charge) { Open.Step(1.f / 60.f); }
	TestTrue(TEXT("Sikter paa nytt med en gang"), Open.Boss.GetView().Move == EBossMove::Aim);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossRingTest, "Hordespill.Boss.RingenTrefferBareIBaandet", BossTest::Flags)
bool FBossRingTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	for (const float Fps : { 12.f, 30.f, 60.f, 144.f, 500.f })
	{
		// Rett foran, midt i aapningen, midt i den motsatte aapningen, og utenfor rekkevidde.
		for (int32 Spot = 0; Spot < 4; ++Spot)
		{
			FArena Arena(EHordeKind::Bellwether, 0.f);
			Arena.Player = FVector2f(300.f, 0.f);
			Arena.RunUntil(EBossMove::Walk, 1.f / Fps, 15.f);
			// Nesten inntil, saa den stamper.
			while (Arena.Boss.GetView().Move != EBossMove::Toll)
			{
				Arena.Player = Arena.Boss.GetView().Position + FVector2f(300.f, 0.f);
				Arena.Step(1.f / Fps);
			}
			const FBossView View = Arena.Boss.GetView();
			const float Distance = Spot == 3 ? 1260.f : 700.f;
			const float Angle = Spot == 0 || Spot == 3 ? View.Angle + UE_HALF_PI : (Spot == 1 ? View.Angle : View.Angle + UE_PI);
			TestEqual(TEXT("Ingen ring mens den varsler"), Arena.Boss.GetRings().Num(), 0);
			float HitAt = -1.f;
			for (float Time = 0.f; Time < 4.f; Time += 1.f / Fps)
			{
				if (Arena.Boss.GetRings().Num() > 0 || Arena.Boss.GetView().Move == EBossMove::Toll)
				{
					Arena.Player = Arena.Boss.GetView().Position + Direction(Angle) * Distance;
					if (Arena.Boss.GetRings().Num() > 0) { Arena.Player = Arena.Boss.GetRings()[0].Center + Direction(Angle) * Distance; }
				}
				else if (Time > 1.5f) { break; }
				const int32 Hits = Arena.RingHits;
				Arena.Step(1.f / Fps);
				if (Arena.RingHits > Hits && HitAt < 0.f && Arena.Boss.GetRings().Num() > 0) { HitAt = Arena.Boss.GetRings()[0].Radius; }
			}
			TestEqual(FString::Printf(TEXT("Treff ved %.0f FPS, sted %d"), Fps, Spot), Arena.RingHits, Spot == 0 ? 1 : 0);
			if (Spot == 0) { TestTrue(FString::Printf(TEXT("Treffer foerst naar baandet er framme (%.0f)"), HitAt), HitAt >= 700.f - 54.f && HitAt < 700.f - 53.f + 560.f / Fps); }
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossLaneTest, "Hordespill.Boss.VarseletDekkerStormingen", BossTest::Flags)
bool FBossLaneTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	/** Spilleren staar stille et sted i forhold til banen fra retningen laases. */
	auto IsHit = [this](float Along, float Aside)
	{
		FArena Arena(EHordeKind::Bellwether, 0.f);
		Arena.RunUntil(EBossMove::Aim, 1.f / 60.f, 15.f);
		while (Arena.Boss.GetView().Move == EBossMove::Aim && !Arena.Boss.GetView().bLocked) { Arena.Step(1.f / 60.f); }
		const FBossView Lane = Arena.Boss.GetView();
		Arena.Player = Lane.LaneStart + Lane.LaneDirection * (Along < 0.f ? Lane.LaneLength - Along : Along) + FVector2f(-Lane.LaneDirection.Y, Lane.LaneDirection.X) * Aside;
		Arena.PlayerVelocity = FVector2f(0.f, 0.f);
		const int32 Before = Arena.TouchHits;
		while (Arena.Boss.GetView().Move == EBossMove::Aim || Arena.Boss.GetView().Move == EBossMove::Charge) { Arena.Step(1.f / 60.f); }
		return Arena.TouchHits > Before;
	};
	float Side = 0.f;
	for (float Aside = 100.f; Aside < 400.f; Aside += 5.f) { if (IsHit(700.f, Aside)) { Side = Aside; } }
	float End = 0.f;
	// Negativt er forbi enden av banen.
	for (float Past = 50.f; Past < 400.f; Past += 5.f) { if (IsHit(-Past, 0.f)) { End = Past; } }
	AddInfo(FString::Printf(TEXT("BANE treffer %.0f cm til siden og %.0f cm forbi enden"), Side, End));
	TestTrue(TEXT("Treffer midt i banen"), IsHit(700.f, 0.f));
	TestTrue(TEXT("Strekene staar der treffet slutter"), Side <= BossTuning::LaneHalf && Side > BossTuning::LaneHalf - 35.f);
	TestTrue(TEXT("Banen er lang nok"), End <= BossTuning::LaneBody && End > BossTuning::LaneBody - 50.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossTollAreaTest, "Hordespill.Boss.VarseletDekkerRingen", BossTest::Flags)
bool FBossTollAreaTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	// Hele ringen rundt, inne i omraadet og rett utenfor. Aapningene i varselet skal vaere de samme som i ringen.
	for (const float Distance : { 400.f, 800.f, FBossRing::MaxRadius - 60.f, FBossRing::MaxRadius + 60.f })
	{
		for (int32 Way = 0; Way < 24; ++Way)
		{
			FArena Arena(EHordeKind::Bellwether, 0.f);
			while (Arena.Boss.GetView().Move != EBossMove::Toll && Arena.RunTime < 30.f)
			{
				Arena.Step(1.f / 60.f);
				if (Arena.Boss.GetView().IsActive()) { Arena.Player = Arena.Boss.GetView().Position + FVector2f(300.f, 0.f); }
			}
			FBossRing Warned;
			Warned.Center = Arena.Boss.GetView().Position;
			Warned.GapAngle = Arena.Boss.GetView().Angle;
			const float Angle = Warned.GapAngle + UE_TWO_PI * (static_cast<float>(Way) + 0.5f) / 24.f;
			// Kanten av aapningen er ikke skarp for en som har bredde.
			const float Off = FMath::Abs(FMath::Atan2(FMath::Sin(2.f * (Angle - Warned.GapAngle)), FMath::Cos(2.f * (Angle - Warned.GapAngle)))) * 0.5f;
			if (FMath::Abs(Off - FBossRing::GapHalf) < 0.12f) { continue; }
			Arena.Player = Warned.Center + Direction(Angle) * Distance;
			for (int32 Frame = 0; Frame < 60 * 4 && (Arena.Boss.GetView().Move == EBossMove::Toll || Arena.Boss.GetRings().Num() > 0); ++Frame) { Arena.Step(1.f / 60.f); }
			const bool bInside = Distance < FBossRing::MaxRadius && !Warned.IsGap(Angle);
			TestEqual(FString::Printf(TEXT("%.0f cm, retning %d"), Distance, Way), Arena.RingHits > 0, bInside);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossNoticeTest, "Hordespill.Boss.NavnetPaaAngrepetVisesKort", BossTest::Flags)
bool FBossNoticeTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	for (const EHordeKind Kind : { EHordeKind::Bellwether, EHordeKind::MotherLantern })
	{
		FArena Arena(Kind, 0.f);
		float Longest = 0.f;
		float Now = 0.f;
		int32 Names = 0;
		for (int32 Frame = 0; Frame < 60 * 40; ++Frame)
		{
			Arena.Step(1.f / 60.f);
			const bool bNow = Arena.Boss.GetView().GetAttackNotice() > 0.f;
			if (bNow && Now <= 0.f) { ++Names; }
			Now = bNow ? Now + 1.f / 60.f : 0.f;
			Longest = FMath::Max(Longest, Now);
		}
		TestTrue(TEXT("Angrepene faar navn"), Names > 5);
		TestTrue(TEXT("Aldri lenge"), Longest <= BossTuning::NoticeTime + 0.05f);
		Arena.KillBoss();
		Arena.Step(1.f / 60.f);
		TestEqual(TEXT("Borte naar bossen er slaatt"), Arena.Boss.GetView().GetAttackNotice(), 0.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossDodgeTest, "Hordespill.Boss.AltKanUnngaas", BossTest::Flags)
bool FBossDodgeTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	const FVector2f Starts[] = { FVector2f(0.f, 0.f), FVector2f(2500.f, 0.f), FVector2f(-2600.f, -2600.f) };
	for (const EHordeKind Kind : { EHordeKind::Bellwether, EHordeKind::MotherLantern })
	{
		// Helt, under halvt liv, og under halvt liv naar den kommer for fjerde gang.
		for (int32 Stage = 0; Stage < 3; ++Stage)
		{
			const float Health = Stage == 0 ? 1.f : 0.4f;
			int32 Attacks = 0;
			int32 Hits = 0;
			int32 Rings = 0;
			int32 Orbs = 0;
			float Seconds = 0.f;
			for (int32 Run = 0; Run < 6; ++Run)
			{
				FArena Arena(Kind, 0.f, Run + 1);
				if (Stage == 2)
				{
					Arena.RunUntil(Kind == EHordeKind::Bellwether ? EBossMove::Walk : EBossMove::Glide, 0.05f, 10.f);
					Arena.SkipToRound(3);
					TestEqual(TEXT("Fjerde gang"), Arena.Boss.GetView().Round, 3);
					Arena.TouchHits = Arena.RingHits = Arena.OrbHits = 0;
				}
				Arena.Player = Starts[Run % 3];
				if (Arena.FindBoss() != INDEX_NONE && FVector2f::Distance(Arena.Player, Arena.Boss.GetView().Position) < 700.f) { Arena.Player = Arena.Player * -0.8f; }
				EBossMove Last = EBossMove::None;
				for (int32 Frame = 0; Frame < 60 * 45; ++Frame)
				{
					if (Frame % 6 == 0) { Dodge(Arena); }
					Arena.SetHealth(Health);
					Arena.Step(1.f / 60.f);
					// Spilleren skyter ned horden hun har rundt seg.
					if (Frame % 20 == 0)
					{
						const int32 Near = Arena.Sim.FindNearest(Arena.Player, 700.f);
						if (Near != INDEX_NONE && Near != Arena.FindBoss()) { Arena.Sim.Trample(Arena.Sim.GetPosition(Near), 1.f, 100.f, 0.f, Arena.Boss.GetView().Slot); }
					}
					const EBossMove Move = Arena.Boss.GetView().Move;
					if (Move != Last && (Move == EBossMove::Charge || Move == EBossMove::Toll || Move == EBossMove::Fan || Move == EBossMove::Spiral || Move == EBossMove::Call)) { ++Attacks; }
					Last = Move;
				}
				Hits += Arena.TouchHits + Arena.RingHits + Arena.OrbHits;
				Rings += Arena.RingHits;
				Orbs += Arena.OrbHits;
				Seconds += 45.f;
				TestTrue(TEXT("Aldri for mange kuler"), Arena.MostShots <= FEnemyShotSim::MaxShots);
			}
			AddInfo(FString::Printf(TEXT("UNNGAA %s trinn %d: %d treff (%d ring, %d kule) av %d angrep"), Kind == EHordeKind::Bellwether ? TEXT("Bellwether") : TEXT("Lantern"), Stage, Hits, Rings, Orbs, Attacks));
			TestTrue(TEXT("Angriper jevnlig"), static_cast<float>(Attacks) > Seconds / 7.f);
			TestTrue(TEXT("En enkel spiller gaar nesten alltid fri"), Hits * 12 <= Attacks);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossLanternViewTest, "Hordespill.Boss.LanternHolderSegIBildet", BossTest::Flags)
bool FBossLanternViewTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	// Kameraet er 2150 cm unna i 45 grader, og hun er rundt 500 cm hoey med svevet. Da synes toppen bare naar hun er mindre enn dette foran spilleren (+X).
	constexpr float MostAhead = 220.f;
	for (int32 Seed = 1; Seed <= 4; ++Seed)
	{
		FArena Arena(EHordeKind::MotherLantern, 0.f, Seed);
		int32 Seen = 0;
		int32 Total = 0;
		for (int32 Index = 0; Index < 60 * 60; ++Index)
		{
			const float Time = static_cast<float>(Index) / 60.f;
			Arena.PlayerVelocity = FVector2f(FMath::Cos(Time * 0.4f + Seed), FMath::Sin(Time * 0.4f + Seed)) * 150.f;
			Arena.Step(1.f / 60.f);
			const int32 Boss = Arena.FindBoss();
			if (Time < 8.f || Boss == INDEX_NONE) { continue; }
			const FVector2f Off = Arena.Sim.GetPosition(Boss) - Arena.Player;
			++Total;
			Seen += Off.X < MostAhead && Off.X > -650.f && FMath::Abs(Off.Y) < 720.f ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("Hele henne synes det meste av tiden (%d av %d)"), Seen, Total), Total > 0 && Seen > Total * 3 / 5);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossLanternTest, "Hordespill.Boss.LanternLanderInneIArenaen", BossTest::Flags)
bool FBossLanternTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	for (const float Fps : { 30.f, 144.f })
	{
		FArena Arena(EHordeKind::MotherLantern, 0.f, 3);
		Arena.Player = FVector2f(2700.f, -2700.f);
		int32 Landings = 0;
		int32 Patterns = 0;
		int32 PatternsAtLanding = -1;
		float Rested = 0.f;
		int32 MostSkitters = 0;
		float Furthest = 0.f;
		EBossMove Last = EBossMove::None;
		for (float Time = 0.f; Time < 60.f; Time += 1.f / Fps)
		{
			Arena.Step(1.f / Fps);
			const FBossView& View = Arena.Boss.GetView();
			if (!View.IsActive()) { continue; }
			Furthest = FMath::Max(Furthest, FMath::Max(FMath::Abs(View.Position.X), FMath::Abs(View.Position.Y)));
			MostSkitters = FMath::Max(MostSkitters, Arena.Sim.GetAliveCount(EHordeKind::Skitter));
			if (View.Move != Last)
			{
				if (View.Move == EBossMove::Fan || View.Move == EBossMove::Spiral || View.Move == EBossMove::Call) { ++Patterns; }
				if (View.Move == EBossMove::Rest)
				{
					++Landings;
					if (PatternsAtLanding >= 0) { TestEqual(TEXT("Tre moenstre mellom hver landing"), Patterns - PatternsAtLanding, 3); }
					PatternsAtLanding = Patterns;
					TestTrue(TEXT("Lander der spilleren kan naa henne"), (View.Position - Arena.Player).Size() < 1200.f);
					TestTrue(TEXT("Staar stille"), View.Velocity.Size() < 60.f);
				}
				Last = View.Move;
			}
			if (View.Move == EBossMove::Rest)
			{
				Rested += 1.f / Fps;
				TestEqual(TEXT("Ufarlig aa beroere"), Arena.Sim.GetTouchDamage(Arena.FindBoss()), 0.f);
			}
		}
		AddInfo(FString::Printf(TEXT("LANTERN %.0f FPS: %d landinger, %d moenstre, hoeyst %d Skitters og %d kuler"), Fps, Landings, Patterns, MostSkitters, Arena.MostShots));
		TestTrue(TEXT("Lander flere ganger"), Landings >= 3);
		TestEqual(TEXT("Hviler like lenge ved alle bildefrekvenser"), Rested / static_cast<float>(Landings), BossTuning::RestTime, 0.3f);
		TestTrue(TEXT("Er alltid inne i arenaen"), Furthest <= Hordespill::ArenaHalfSize - 169.f);
		TestTrue(TEXT("Kaller paa Skitters, men ikke for mange"), MostSkitters >= 8 && MostSkitters < BossTuning::MaxSkitters + 10);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossPatternRateTest, "Hordespill.Boss.MoenstreneErLikeVedAlleBildefrekvenser", BossTest::Flags)
bool FBossPatternRateTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	int32 Reference = -1;
	for (const float Fps : { 300.f, 30.f, 60.f, 500.f })
	{
		FArena Arena(EHordeKind::MotherLantern, 0.f);
		Arena.RunUntil(EBossMove::Fan, 1.f / Fps, 15.f);
		const float Gap = Arena.Boss.GetView().Angle;
		TestEqual(TEXT("Varsler foer foerste kule"), Arena.Shots.GetShots().Num(), 0);
		while (Arena.Shots.GetShots().Num() == 0) { Arena.Step(1.f / Fps); }
		const FVector2f Center = Arena.Boss.GetView().Position;
		bool bClear = true;
		for (const FEnemyShot& Shot : Arena.Shots.GetShots())
		{
			const FVector2f Offset = Shot.Position - Center;
			bClear &= Offset.X * FMath::Cos(Gap) + Offset.Y * FMath::Sin(Gap) < Offset.Size() * 0.95f;
		}
		TestTrue(TEXT("Aapningen er tom"), bClear);
		int32 Total = Arena.Shots.GetShots().Num();
		Arena.RunUntil(EBossMove::Spiral, 1.f / Fps, 15.f);
		// Teller bare nye kuler.
		while (Arena.Boss.GetView().Move == EBossMove::Spiral)
		{
			Arena.Step(1.f / Fps);
			for (const FEnemyShot& Shot : Arena.Shots.GetShots()) { if (Shot.Age <= 1.01f / Fps) { ++Total; } }
		}
		if (Reference < 0) { Reference = Total; }
		TestEqual(FString::Printf(TEXT("Like mange kuler ved %.0f FPS"), Fps), Total, Reference);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossScheduleTest, "Hordespill.Boss.KommerTilRettTid", BossTest::Flags)
bool FBossScheduleTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	FArena Arena(EHordeKind::Bellwether, 180.f);
	Arena.Player = FVector2f(2900.f, 2900.f);
	auto RunTo = [&Arena](float Until)
	{
		int32 Most = 0;
		while (Arena.RunTime < Until)
		{
			Arena.Step(1.f / 30.f);
			Most = FMath::Max(Most, Arena.CountBosses());
		}
		return Most;
	};
	EHordeKind Kind = EHordeKind::Count;
	TestEqual(TEXT("Ingen boss foer tiden"), RunTo(177.f), 0);
	TestEqual(TEXT("Ikke noe varsel ennaa"), Arena.Boss.GetAnnouncement(Kind), 0.f);
	RunTo(178.5f);
	TestTrue(TEXT("Varsler"), Arena.Boss.GetAnnouncement(Kind) > 0.9f && Kind == EHordeKind::Bellwether);
	TestEqual(TEXT("Hele horden foer bossen"), Arena.Boss.GetSpawnScale(), 1.f);
	while (Arena.CountBosses() == 0 && Arena.RunTime < 182.f) { Arena.Step(1.f / 30.f); }
	TestEqual(TEXT("Kommer etter tre minutter"), Arena.RunTime, 180.f, 0.2f);
	TestTrue(TEXT("Kommer utenfra, inne i arenaen"), (Arena.Boss.GetView().Position - Arena.Player).Size() > 1300.f);
	TestTrue(TEXT("Mindre horde naa"), Arena.Boss.GetSpawnScale() < 0.5f);
	const float FirstHealth = Arena.Sim.GetState(Arena.FindBoss()).MaxHealth;

	// Den foerste lever forbi tiden for den neste.
	TestEqual(TEXT("Aldri to samtidig"), RunTo(400.f), 1);
	TestEqual(TEXT("Fortsatt den foerste"), Arena.Sim.GetAliveCount(EHordeKind::Bellwether), 1);
	Arena.KillBoss();
	Arena.Step(1.f / 30.f);
	TestEqual(TEXT("Full horde igjen"), Arena.Boss.GetSpawnScale(), 1.f);
	TestEqual(TEXT("Faar en pause"), RunTo(419.5f), 0);
	RunTo(421.f);
	TestEqual(TEXT("Saa kommer Mother Lantern"), Arena.Sim.GetAliveCount(EHordeKind::MotherLantern), 1);
	Arena.KillBoss();
	TestEqual(TEXT("Neste venter paa sin tid"), RunTo(539.f), 0);
	RunTo(541.f);
	TestEqual(TEXT("Bellwether kommer tilbake"), Arena.Sim.GetAliveCount(EHordeKind::Bellwether), 1);
	TestEqual(TEXT("Med mer liv"), Arena.Sim.GetState(Arena.FindBoss()).Health, FirstHealth * 1.6f, 1.f);

	// Ny runde begynner forfra.
	Arena.Sim.Reset(2);
	Arena.Boss.Reset(2);
	Arena.RunTime = 0.f;
	TestFalse(TEXT("Ingen boss etter nullstilling"), Arena.Boss.GetView().IsActive());
	TestEqual(TEXT("Ingen ringer etter nullstilling"), Arena.Boss.GetRings().Num(), 0);
	TestEqual(TEXT("Stille igjen"), RunTo(177.f), 0);
	RunTo(181.f);
	TestEqual(TEXT("Samme foerste boss"), Arena.Sim.GetState(Arena.FindBoss()).MaxHealth, FirstHealth);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossUnevenTest, "Hordespill.Boss.KommerEnGangVedUjevnBildefrekvens", BossTest::Flags)
bool FBossUnevenTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	const float Rates[] = { 1.f / 240.f, 1.f / 20.f, 1.f / 60.f, 1.f / 10.f, 1.f / 144.f };
	for (int32 Seed = 0; Seed < 3; ++Seed)
	{
		FArena Arena(EHordeKind::Bellwether, 180.f);
		Arena.Player = FVector2f(2900.f, 2900.f);
		int32 Arrivals = 0;
		int32 Before = 0;
		float ArrivedAt = 0.f;
		bool bPaused = false;
		for (int32 Frame = 0; Arena.RunTime < 200.f; ++Frame)
		{
			// Pause midt i varselet: klokka staar, saa ingenting skal komme.
			if (!bPaused && Arena.RunTime > 179.f)
			{
				bPaused = true;
				for (int32 Still = 0; Still < 600; ++Still) { Arena.Step(0.f); }
				TestEqual(TEXT("Ingen boss under pausen"), Arena.CountBosses(), 0);
			}
			Arena.Step(Rates[(Frame + Seed) % UE_ARRAY_COUNT(Rates)]);
			const int32 Now = Arena.CountBosses();
			if (Now > Before) { ++Arrivals; ArrivedAt = Arena.RunTime; }
			Before = Now;
		}
		TestEqual(TEXT("Bossen kommer en gang"), Arrivals, 1);
		TestEqual(TEXT("Til rett tid"), ArrivedAt, 180.f, 0.3f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossCalmTest, "Hordespill.Boss.RolerSegNaarRundenErOver", BossTest::Flags)
bool FBossCalmTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	FArena Arena(EHordeKind::Bellwether, 0.f);
	Arena.RunUntil(EBossMove::Charge, 1.f / 60.f, 15.f);
	Arena.Boss.Step(1.f / 60.f, Arena.RunTime, Arena.Player, false, Arena.Sim, Arena.Shots, [this](float, const FVector2f&) { AddError(TEXT("Skader etter doeden")); return true; });
	const FHordeEnemyState& State = Arena.Sim.GetState(Arena.FindBoss());
	TestFalse(TEXT("Styres ikke lenger"), State.bDriven || State.bThroughPlayer);
	TestEqual(TEXT("Vanlig beroering"), State.TouchScale, 1.f);
	TestEqual(TEXT("Ingen ringer"), Arena.Boss.GetRings().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossRootTest, "Hordespill.Boss.RoettenePauserStormingen", BossTest::Flags)
bool FBossRootTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	FArena Arena(EHordeKind::Bellwether, 0.f);
	Arena.Player = FVector2f(-500.f, 0.f);
	Arena.RunUntil(EBossMove::Charge, 1.f / 60.f, 15.f);
	for (int32 Index = 0; Index < 20; ++Index) { Arena.Step(1.f / 60.f); }
	const int32 Boss = Arena.FindBoss();
	Arena.Sim.ApplyEffect(Boss, EHordeEffect::Rooted);
	const FVector2f Held = Arena.Sim.GetPosition(Boss);
	Arena.Step(1.f / 60.f);
	TestEqual(TEXT("Staar fast"), (Arena.Sim.GetPosition(Boss) - Held).Size(), 0.f, 0.1f);
	int32 Frames = 0;
	while (Arena.Boss.GetView().Move == EBossMove::Charge && Frames < 600)
	{
		Arena.Step(1.f / 60.f);
		++Frames;
	}
	const FBossView& View = Arena.Boss.GetView();
	TestTrue(TEXT("Stormer videre naar roettene slipper"), (View.Position - View.LaneStart).Size() > 1200.f);
	TestTrue(TEXT("Blir ferdig"), Frames < 200);

	// Fanget hele tiden: hjernen gaar likevel videre.
	FArena Stuck(EHordeKind::Bellwether, 0.f);
	int32 Tolls = 0;
	EBossMove Last = EBossMove::None;
	for (int32 Index = 0; Index < 60 * 40; ++Index)
	{
		const int32 Found = Stuck.FindBoss();
		if (Found != INDEX_NONE) { Stuck.Sim.ApplyEffect(Found, EHordeEffect::Rooted); }
		Stuck.Step(1.f / 60.f);
		const EBossMove Move = Stuck.Boss.GetView().Move;
		if (Move == EBossMove::Toll && Last != Move) { ++Tolls; }
		Last = Move;
	}
	TestTrue(TEXT("Staar ikke fast i ett angrep"), Tolls > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossShotCapTest, "Hordespill.Boss.KulenePasserITaket", BossTest::Flags)
bool FBossShotCapTest::RunTest(const FString& Parameters)
{
	using namespace BossTest;
	FArena Arena(EHordeKind::MotherLantern, 0.f);
	Arena.RunUntil(EBossMove::Glide, 1.f / 60.f, 10.f);
	// Taket er nesten naadd av andre fiender.
	FEnemyShot Still;
	Still.Position = FVector2f(-2900.f, -2900.f);
	Still.Life = 1000.f;
	for (int32 Index = 0; Index < 390; ++Index) { Arena.Shots.Add(Still); }
	for (int32 Index = 0; Index < 60 * 30; ++Index)
	{
		Arena.SetHealth(0.4f);
		Arena.Step(1.f / 60.f);
	}
	TestTrue(TEXT("Taaler et fullt tak"), Arena.MostShots <= FEnemyShotSim::MaxShots);
	Arena.KillBoss();
	Arena.Step(1.f / 60.f);
	TestEqual(TEXT("Kulene slukner naar hun faller"), Arena.Shots.GetShots().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossNextTest, "Hordespill.Boss.RundenVetHvemSomKommerOgErSlaatt", BossTest::Flags)
bool FBossNextTest::RunTest(const FString& Parameters)
{
	const FVector2f Player(0.f, 0.f);
	FHordeSim Sim(1);
	FEnemyShotSim Shots;
	FBossSim Boss(1);
	EHordeKind Kind = EHordeKind::Count;
	float Time = 0.f;
	TestTrue(TEXT("Den foerste er kjent fra start"), Boss.GetNext(Kind, Time) && Kind == EHordeKind::Bellwether);
	TestEqual(TEXT("Etter tre minutter"), Time, BossTuning::Period);

	float RunTime = BossTuning::Period - 5.f;
	auto Run = [&](float Seconds)
	{
		for (float Left = Seconds; Left > 0.f; Left -= 1.f / 60.f)
		{
			RunTime += 1.f / 60.f;
			Boss.Step(1.f / 60.f, RunTime, Player, true, Sim, Shots, [](float, const FVector2f&) { return false; });
			Sim.Step(1.f / 60.f, Player, true);
		}
	};
	Run(6.f);
	TestFalse(TEXT("Ingen neste mens bossen lever"), Boss.GetNext(Kind, Time));
	const int32 Index = Sim.FindNearest(Player, 5000.f);
	Sim.HitAlongSegment(Sim.GetPosition(Index), Sim.GetPosition(Index), 1.f, 100000.f, 0.f);
	Run(0.1f);
	TestEqual(TEXT("En er slaatt"), Boss.GetDefeated().Num(), 1);
	TestTrue(TEXT("Saa kommer den andre"), Boss.GetNext(Kind, Time) && Kind == EHordeKind::MotherLantern);
	TestEqual(TEXT("Til fast tid"), Time, 2.f * BossTuning::Period);

	Boss.Reset(2);
	TestEqual(TEXT("Ny runde begynner paa nytt"), Boss.GetDefeated().Num(), 0);
	TestTrue(TEXT("Med den foerste igjen"), Boss.GetNext(Kind, Time) && Kind == EHordeKind::Bellwether);
	return true;
}

#endif
