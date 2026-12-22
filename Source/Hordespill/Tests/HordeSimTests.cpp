#include "../HordeSim.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace HordeSimTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr float Frame = 1.f / 60.f;
	const FVector2f Center(0.f, 0.f);

	void Run(FHordeSim& Sim, float Seconds, const FVector2f& Player, float Delta = Frame)
	{
		for (float Time = 0.f; Time < Seconds; Time += Delta) { Sim.Step(Delta, Player, true); }
	}

	bool AllInsideArena(const FHordeSim& Sim)
	{
		for (int32 Index = 0; Index < Sim.Num(); ++Index)
		{
			const FVector2f Position = Sim.GetPosition(Index);
			const float Limit = Hordespill::ArenaHalfSize - Sim.GetRadius(Index) + 0.1f;
			// Skrevet slik at NaN ogsaa gir false.
			if (!(FMath::Abs(Position.X) <= Limit && FMath::Abs(Position.Y) <= Limit)) { return false; }
		}
		return true;
	}

	/** Minste avstand mellom to fiender, delt paa summen av radiene. */
	float SmallestSpacing(const FHordeSim& Sim)
	{
		float Smallest = 10.f;
		for (int32 A = 0; A < Sim.Num(); ++A)
		{
			for (int32 B = A + 1; B < Sim.Num(); ++B)
			{
				const float Distance = FMath::Sqrt(FVector2f::DistSquared(Sim.GetPosition(A), Sim.GetPosition(B)));
				Smallest = FMath::Min(Smallest, Distance / (Sim.GetRadius(A) + Sim.GetRadius(B)));
			}
		}
		return Smallest;
	}

	/** Minste avstand fra spillerens kropp til en fiendekropp. Negativ betyr overlapp. */
	float SmallestPlayerGap(const FHordeSim& Sim, const FVector2f& Player)
	{
		float Smallest = 100000.f;
		for (int32 Index = 0; Index < Sim.Num(); ++Index)
		{
			const float Distance = FMath::Sqrt(FVector2f::DistSquared(Sim.GetPosition(Index), Player));
			Smallest = FMath::Min(Smallest, Distance - Sim.GetRadius(Index) - Hordespill::PlayerRadius);
		}
		return Smallest;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeChaseTest, "Hordespill.Horde.JagerSpilleren", HordeSimTest::Flags)
bool FHordeChaseTest::RunTest(const FString& Parameters)
{
	FHordeSim Sim(1);
	Sim.AddEnemy(FVector2f(1500.f, 0.f));
	HordeSimTest::Run(Sim, 2.f, HordeSimTest::Center);
	const float Halfway = Sim.GetPosition(0).X;
	TestTrue(TEXT("Naermer seg i omtrent riktig fart"), Halfway < 1150.f && Halfway > 800.f);
	TestTrue(TEXT("Farten peker mot spilleren"), Sim.GetVelocity(0).X < -200.f);
	HordeSimTest::Run(Sim, 6.f, HordeSimTest::Center);
	TestTrue(TEXT("Naar fram til beroering"), Sim.FindTouching(HordeSimTest::Center) == 0);
	TestTrue(TEXT("Staar ikke inne i spilleren"), HordeSimTest::SmallestPlayerGap(Sim, HordeSimTest::Center) > -0.1f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeSpacingTest, "Hordespill.Horde.StablesIkke", HordeSimTest::Flags)
bool FHordeSpacingTest::RunTest(const FString& Parameters)
{
	FHordeSim Sim(2);
	Sim.SetPopulation(300, HordeSimTest::Center);
	HordeSimTest::Run(Sim, 15.f, HordeSimTest::Center);
	const float Spacing = HordeSimTest::SmallestSpacing(Sim);
	TestTrue(FString::Printf(TEXT("Klynge rundt spilleren har luft (%.2f)"), Spacing), Spacing > 0.65f);
	TestTrue(TEXT("Ingen inne i spilleren"), HordeSimTest::SmallestPlayerGap(Sim, HordeSimTest::Center) > -0.1f);

	// Verste start: alle i samme punkt.
	FHordeSim Pile(3);
	for (int32 Index = 0; Index < 50; ++Index) { Pile.AddEnemy(FVector2f(2000.f, 0.f)); }
	HordeSimTest::Run(Pile, 4.f, FVector2f(-2000.f, 0.f));
	const float PileSpacing = HordeSimTest::SmallestSpacing(Pile);
	TestTrue(FString::Printf(TEXT("Haug loeser seg opp (%.2f)"), PileSpacing), PileSpacing > 0.65f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeArenaTest, "Hordespill.Horde.HolderSegIArenaen", HordeSimTest::Flags)
bool FHordeArenaTest::RunTest(const FString& Parameters)
{
	const float Edge = Hordespill::ArenaHalfSize - Hordespill::PlayerRadius;
	const FVector2f Corner(Edge, Edge);
	FHordeSim Sim(4);
	Sim.SetPopulation(400, Corner);
	bool bInside = true;
	bool bOutsidePlayer = true;
	for (int32 Index = 0; Index < 900; ++Index)
	{
		Sim.Step(HordeSimTest::Frame, Corner, true);
		bInside &= HordeSimTest::AllInsideArena(Sim);
		bOutsidePlayer &= HordeSimTest::SmallestPlayerGap(Sim, Corner) > -0.1f;
	}
	TestTrue(TEXT("Alltid inne i arenaen med spilleren i hjoernet"), bInside);
	TestTrue(TEXT("Aldri inne i spilleren i hjoernet"), bOutsidePlayer);

	// Et kraftig dytt mot veggen.
	FHordeSim Pushed(5);
	Pushed.AddEnemy(FVector2f(2900.f, 0.f));
	Pushed.HitAlongSegment(FVector2f(2700.f, 0.f), FVector2f(2900.f, 0.f), 30.f, 1.f, 100000.f);
	HordeSimTest::Run(Pushed, 0.5f, HordeSimTest::Center);
	TestTrue(TEXT("Dytt sender ingen ut"), HordeSimTest::AllInsideArena(Pushed));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeNearestTest, "Hordespill.Horde.NaermesteErRiktig", HordeSimTest::Flags)
bool FHordeNearestTest::RunTest(const FString& Parameters)
{
	FHordeSim Sim(6);
	TestTrue(TEXT("Tom horde gir ingen"), Sim.FindNearest(HordeSimTest::Center, 5000.f) == INDEX_NONE);
	Sim.SetPopulation(250, HordeSimTest::Center);
	FRandomStream Random(77);
	// Drep noen, saa doede som ikke er ryddet enda ogsaa proeves.
	for (int32 Index = 0; Index < 40; ++Index)
	{
		const FVector2f Target = Sim.GetPosition(Random.RandHelper(Sim.Num()));
		Sim.HitAlongSegment(Target, Target, 1.f, 1000.f, 0.f);
	}

	int32 Wrong = 0;
	for (int32 Query = 0; Query < 400; ++Query)
	{
		// Ogsaa utenfor arenaen.
		const FVector2f From(static_cast<float>(Random.FRandRange(-3500.0, 3500.0)), static_cast<float>(Random.FRandRange(-3500.0, 3500.0)));
		const float Range = static_cast<float>(Random.FRandRange(50.0, 2500.0));
		float Expected = Range * Range;
		bool bExpected = false;
		for (int32 Index = 0; Index < Sim.Num(); ++Index)
		{
			const float Squared = FVector2f::DistSquared(Sim.GetPosition(Index), From);
			if (Sim.IsAlive(Index) && Squared <= Expected)
			{
				Expected = Squared;
				bExpected = true;
			}
		}
		const int32 Found = Sim.FindNearest(From, Range);
		if ((Found != INDEX_NONE) != bExpected) { ++Wrong; }
		else if (bExpected && (!Sim.IsAlive(Found) || FVector2f::DistSquared(Sim.GetPosition(Found), From) > Expected + 0.01f)) { ++Wrong; }
	}
	TestTrue(FString::Printf(TEXT("Lik brute force (%d feil)"), Wrong), Wrong == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeSegmentTest, "Hordespill.Horde.SegmentTarFoerste", HordeSimTest::Flags)
bool FHordeSegmentTest::RunTest(const FString& Parameters)
{
	FHordeSim Sim(7);
	Sim.AddEnemy(FVector2f(1200.f, 0.f));
	Sim.AddEnemy(FVector2f(500.f, 0.f));
	Sim.AddEnemy(FVector2f(800.f, 0.f));

	const FHordeSimHit Long = Sim.HitAlongSegment(FVector2f(-2500.f, 0.f), FVector2f(2500.f, 0.f), 10.f, 1.f, 0.f);
	TestTrue(TEXT("Lang bevegelse treffer"), Long.bHit);
	TestEqual(TEXT("Treffer den foerste"), Long.EnemyPosition.X, 500.f, 0.01f);
	const float HitX = -2500.f + 5000.f * Long.Time;
	TestTrue(TEXT("Stopper ved overflaten"), HitX > 430.f && HitX < 460.f);

	const FHordeSimHit Reverse = Sim.HitAlongSegment(FVector2f(2500.f, 0.f), FVector2f(-2500.f, 0.f), 10.f, 1.f, 0.f);
	TestEqual(TEXT("Motsatt vei treffer motsatt ende"), Reverse.EnemyPosition.X, 1200.f, 0.01f);

	TestFalse(TEXT("Bom ved siden av"), Sim.HitAlongSegment(FVector2f(0.f, 200.f), FVector2f(2000.f, 200.f), 10.f, 1.f, 0.f).bHit);
	TestFalse(TEXT("Stopper foer fienden"), Sim.HitAlongSegment(FVector2f(0.f, 0.f), FVector2f(400.f, 0.f), 10.f, 1.f, 0.f).bHit);
	TestFalse(TEXT("Treffer ikke bakover"), Sim.HitAlongSegment(FVector2f(1300.f, 0.f), FVector2f(2500.f, 0.f), 10.f, 1.f, 0.f).bHit);
	TestTrue(TEXT("Stillestaaende kule inni en fiende treffer"), Sim.HitAlongSegment(FVector2f(800.f, 0.f), FVector2f(800.f, 0.f), 10.f, 1.f, 0.f).bHit);

	// Skraatt gjennom en tett horde, mot brute force i sma steg.
	FHordeSim Crowd(8);
	Crowd.SetPopulation(500, HordeSimTest::Center);
	FRandomStream Random(5);
	int32 Wrong = 0;
	for (int32 Shot = 0; Shot < 60; ++Shot)
	{
		const float Angle = Random.FRand() * UE_TWO_PI;
		const FVector2f End(FMath::Cos(Angle) * 2800.f, FMath::Sin(Angle) * 2800.f);
		float FirstTime = 2.f;
		for (int32 Part = 0; Part <= 5600 && FirstTime > 1.f; ++Part)
		{
			const float Time = Part / 5600.f;
			for (int32 Index = 0; Index < Crowd.Num(); ++Index)
			{
				const float Reach = 20.f + Crowd.GetRadius(Index);
				if (FVector2f::DistSquared(Crowd.GetPosition(Index), End * Time) <= Reach * Reach) { FirstTime = Time; break; }
			}
		}
		const FHordeSimHit Hit = Crowd.HitAlongSegment(HordeSimTest::Center, End, 20.f, 0.f, 0.f);
		// Brute force kan bare finne treffet litt for sent (eller misse en ren strimerand).
		if (FirstTime <= 1.f && (!Hit.bHit || Hit.Time > FirstTime + 0.0001f)) { ++Wrong; }
	}
	TestTrue(FString::Printf(TEXT("Foerste treff i tett horde (%d feil)"), Wrong), Wrong == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeKillTest, "Hordespill.Horde.ToTreffDreper", HordeSimTest::Flags)
bool FHordeKillTest::RunTest(const FString& Parameters)
{
	FHordeSim Sim(9);
	Sim.AddEnemy(FVector2f(800.f, 0.f));
	const FVector2f Start(0.f, 0.f);
	const FVector2f End(1500.f, 0.f);

	const FHordeSimHit First = Sim.HitAlongSegment(Start, End, Hordespill::FireballRadius, Hordespill::FireballDamage, 500.f);
	TestTrue(TEXT("Foerste treffer uten aa drepe"), First.bHit && !First.bKilled);
	const float Before = Sim.GetPosition(0).X;
	Sim.Step(HordeSimTest::Frame, HordeSimTest::Center, true);
	TestTrue(TEXT("Treffet dytter bakover"), Sim.GetPosition(0).X > Before);
	TestTrue(TEXT("Treffet blinker"), Sim.GetState(0).Flash > 0.f);

	const FHordeSimHit Second = Sim.HitAlongSegment(Start, End, Hordespill::FireballRadius, Hordespill::FireballDamage, 500.f);
	TestTrue(TEXT("Andre dreper"), Second.bHit && Second.bKilled);
	TestEqual(TEXT("Ingen levende"), Sim.GetAliveCount(), 0);
	TestEqual(TEXT("En drept"), Sim.GetKillCount(), 1);

	// Samme rute, foer opprydding: den doede kan hverken treffes, finnes eller telles igjen.
	TestFalse(TEXT("Doed kan ikke treffes"), Sim.HitAlongSegment(Start, End, Hordespill::FireballRadius, Hordespill::FireballDamage, 500.f).bHit);
	TestTrue(TEXT("Doed kan ikke finnes"), Sim.FindNearest(HordeSimTest::Center, 5000.f) == INDEX_NONE);
	TestEqual(TEXT("Fortsatt en drept"), Sim.GetKillCount(), 1);
	TestEqual(TEXT("Doedsanimasjon i gang"), Sim.GetDying().Num(), 1);
	HordeSimTest::Run(Sim, 0.5f, HordeSimTest::Center);
	TestEqual(TEXT("Doedsanimasjon ferdig"), Sim.GetDying().Num(), 0);
	TestEqual(TEXT("Ryddet bort"), Sim.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeCurveTest, "Hordespill.Horde.SpawnkurvenVokser", HordeSimTest::Flags)
bool FHordeCurveTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Tom ved start"), FHordeSim::SpawnedByTime(0.f), 0);
	const int32 AtFive = FHordeSim::SpawnedByTime(5.f);
	TestTrue(FString::Printf(TEXT("Lett start (%d)"), AtFive), AtFive >= 22 && AtFive <= 45);
	const int32 AtTwoAndHalf = FHordeSim::SpawnedByTime(150.f);
	TestTrue(FString::Printf(TEXT("Mange hundre etter 2,5 min (%d)"), AtTwoAndHalf), AtTwoAndHalf >= 400 && AtTwoAndHalf <= 1200);

	bool bNeverFalls = true;
	bool bGrowsFaster = true;
	for (int32 Second = 1; Second <= 900; ++Second)
	{
		bNeverFalls &= FHordeSim::SpawnedByTime(static_cast<float>(Second)) >= FHordeSim::SpawnedByTime(static_cast<float>(Second - 1));
	}
	for (float Time = 25.f; Time < 600.f; Time += 25.f)
	{
		const int32 ThisWave = FHordeSim::SpawnedByTime(Time + 25.f) - FHordeSim::SpawnedByTime(Time);
		const int32 NextWave = FHordeSim::SpawnedByTime(Time + 50.f) - FHordeSim::SpawnedByTime(Time + 25.f);
		bGrowsFaster &= NextWave > ThisWave;
	}
	TestTrue(TEXT("Synker aldri"), bNeverFalls);
	TestTrue(TEXT("Hver boelge er stoerre enn forrige"), bGrowsFaster);

	FHordeSim Sim(10);
	for (float Time = 0.f; Time < 30.f; Time += HordeSimTest::Frame)
	{
		Sim.UpdateSpawning(Time, HordeSimTest::Center);
		Sim.Step(HordeSimTest::Frame, HordeSimTest::Center, true);
	}
	TestTrue(TEXT("Simuleringen foelger kurven"), FMath::Abs(Sim.GetAliveCount() - FHordeSim::SpawnedByTime(30.f)) <= 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeSpawnDistanceTest, "Hordespill.Horde.SpawnerAldriNaerSpilleren", HordeSimTest::Flags)
bool FHordeSpawnDistanceTest::RunTest(const FString& Parameters)
{
	const float Edge = Hordespill::ArenaHalfSize;
	const FVector2f Players[] = {
		FVector2f(0.f, 0.f), FVector2f(Edge, Edge), FVector2f(-Edge, Edge), FVector2f(Edge, -Edge),
		FVector2f(-Edge, -Edge), FVector2f(Edge, 0.f), FVector2f(0.f, -Edge), FVector2f(1400.f, -900.f) };
	FHordeSim Sim(11);
	int32 TooClose = 0;
	int32 TooFar = 0;
	int32 Outside = 0;
	for (const FVector2f& Player : Players)
	{
		for (int32 Index = 0; Index < 1000; ++Index)
		{
			const FVector2f Point = Sim.PickSpawnPoint(Player);
			const float Distance = FMath::Sqrt(FVector2f::DistSquared(Point, Player));
			if (Distance < FHordeSim::SpawnMinDistance - 1.f) { ++TooClose; }
			if (Distance > FHordeSim::SpawnMaxDistance + 1.f) { ++TooFar; }
			if (FMath::Abs(Point.X) > Edge || FMath::Abs(Point.Y) > Edge) { ++Outside; }
		}
	}
	TestEqual(TEXT("Ingen for naer"), TooClose, 0);
	TestEqual(TEXT("Ingen for langt unna"), TooFar, 0);
	TestEqual(TEXT("Ingen utenfor arenaen"), Outside, 0);

	// Fast bestand er spredt, men heller ikke oppaa spilleren.
	Sim.SetPopulation(1000, Players[1]);
	TestTrue(TEXT("Fast bestand holder avstand"), HordeSimTest::SmallestPlayerGap(Sim, Players[1]) > 500.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeResetTest, "Hordespill.Horde.Nullstilling", HordeSimTest::Flags)
bool FHordeResetTest::RunTest(const FString& Parameters)
{
	FHordeSim Sim(12);
	Sim.SetPopulation(200, HordeSimTest::Center);
	HordeSimTest::Run(Sim, 1.f, HordeSimTest::Center);
	Sim.HitAlongSegment(HordeSimTest::Center, FVector2f(2900.f, 0.f), 300.f, 1000.f, 0.f);
	TestEqual(TEXT("Noen er drept foer nullstilling"), Sim.GetKillCount(), 1);

	Sim.Reset(12);
	TestEqual(TEXT("Ingen fiender"), Sim.Num(), 0);
	TestEqual(TEXT("Ingen levende"), Sim.GetAliveCount(), 0);
	TestEqual(TEXT("Ingen drepte"), Sim.GetKillCount(), 0);
	TestEqual(TEXT("Ingen doende"), Sim.GetDying().Num(), 0);
	TestTrue(TEXT("Ingen aa finne"), Sim.FindNearest(HordeSimTest::Center, 10000.f) == INDEX_NONE);

	// Samme froe gir samme runde.
	FHordeSim Fresh(12);
	Sim.SetPopulation(100, HordeSimTest::Center);
	Fresh.SetPopulation(100, HordeSimTest::Center);
	HordeSimTest::Run(Sim, 1.f, HordeSimTest::Center);
	HordeSimTest::Run(Fresh, 1.f, HordeSimTest::Center);
	bool bSame = Sim.Num() == Fresh.Num();
	for (int32 Index = 0; bSame && Index < Sim.Num(); ++Index) { bSame = Sim.GetPosition(Index) == Fresh.GetPosition(Index); }
	TestTrue(TEXT("Samme froe gir samme resultat"), bSame);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeTouchTest, "Hordespill.Horde.StorFiendeTrefferSelvOmEnLitenErNaermere", HordeSimTest::Flags)
bool FHordeTouchTest::RunTest(const FString& Parameters)
{
	// Rekkevidden er spilleren + fienden + margin: 87 cm for radius 37 og 98 cm for radius 48.
	FHordeSim Sim(1);
	for (int32 Index = 0; Index < 400; ++Index) { Sim.AddEnemy(FVector2f(-2800.f + (Index % 20) * 140.f, 400.f + (Index / 20) * 120.f)); }
	int32 Small = 0;
	int32 Large = 0;
	for (int32 Index = 1; Index < Sim.Num(); ++Index)
	{
		if (Sim.GetRadius(Index) < Sim.GetRadius(Small)) { Small = Index; }
		if (Sim.GetRadius(Index) > Sim.GetRadius(Large)) { Large = Index; }
	}
	const float SmallRadius = Sim.GetRadius(Small);
	const float LargeRadius = Sim.GetRadius(Large);
	TestTrue(TEXT("Testen har ulike stoerrelser"), LargeRadius - SmallRadius > 8.f);

	// Samme froe gir samme rekkefoelge og stoerrelser. Bare de to staar ved spilleren, paa hver sin side.
	auto Place = [Small, Large](FHordeSim& Out, float SmallDistance, float LargeDistance)
	{
		for (int32 Index = 0; Index < 400; ++Index)
		{
			const FVector2f Far(2800.f, 2800.f);
			Out.AddEnemy(Index == Small ? FVector2f(SmallDistance, 0.f) : Index == Large ? FVector2f(-LargeDistance, 0.f) : Far);
		}
	};
	const float Reach = Hordespill::PlayerRadius + 10.f;
	FHordeSim Pair(1);
	Place(Pair, Reach + SmallRadius + 2.f, Reach + LargeRadius - 2.f);
	TestEqual(TEXT("Den store treffer, selv om den lille er naermere"), Pair.FindTouching(HordeSimTest::Center), Large);

	FHordeSim Both(1);
	Place(Both, Reach + SmallRadius - 2.f, Reach + LargeRadius - 2.f);
	TestEqual(TEXT("Treffer begge, velges den naermeste"), Both.FindTouching(HordeSimTest::Center), Small);

	FHordeSim None(1);
	Place(None, Reach + SmallRadius + 2.f, Reach + LargeRadius + 2.f);
	TestEqual(TEXT("Utenfor rekkevidde treffer ingen"), None.FindTouching(HordeSimTest::Center), static_cast<int32>(INDEX_NONE));
	return true;
}

namespace HordeSimTest
{
	struct FCrowd
	{
		/** Snittavstand fra midten av gruppen. */
		float Spread = 0.f;
		float Spacing = 0.f;
		/** Snittfart per fiende det siste sekundet, cm/s. */
		float Restlessness = 0.f;
	};

	/** 60 fiender tett i tett rundt spilleren. */
	FCrowd RunCrowd(int32 Fps, float Seconds, int32 Seed = 7)
	{
		FHordeSim Sim(Seed);
		for (int32 Index = 0; Index < 60; ++Index)
		{
			const float Angle = Index * 2.4f;
			Sim.AddEnemy(FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * (100.f + 12.f * FMath::Sqrt(static_cast<float>(Index))));
		}
		const int32 Frames = FMath::RoundToInt(Seconds * Fps);
		FCrowd Out;
		int32 Samples = 0;
		TArray<FVector2f> Before;
		for (int32 FrameIndex = 0; FrameIndex < Frames; ++FrameIndex)
		{
			const bool bMeasure = FrameIndex >= Frames - Fps;
			Before.Reset();
			for (int32 Index = 0; bMeasure && Index < Sim.Num(); ++Index) { Before.Add(Sim.GetPosition(Index)); }
			Sim.Step(1.f / Fps, Center, true);
			for (int32 Index = 0; Index < Before.Num(); ++Index, ++Samples) { Out.Restlessness += (Sim.GetPosition(Index) - Before[Index]).Size() * Fps; }
		}
		FVector2f Middle(0.f, 0.f);
		for (int32 Index = 0; Index < Sim.Num(); ++Index) { Middle += Sim.GetPosition(Index) / static_cast<float>(Sim.Num()); }
		for (int32 Index = 0; Index < Sim.Num(); ++Index) { Out.Spread += (Sim.GetPosition(Index) - Middle).Size() / Sim.Num(); }
		Out.Spacing = SmallestSpacing(Sim);
		Out.Restlessness /= FMath::Max(1, Samples);
		return Out;
	}

	/** Uroen svinger mye fra froe til froe, saa den maales som snitt av flere. */
	FCrowd RunCrowds(int32 Fps, float Seconds)
	{
		constexpr int32 Seeds = 12;
		FCrowd Out;
		Out.Spacing = 10.f;
		for (int32 Seed = 1; Seed <= Seeds; ++Seed)
		{
			const FCrowd Crowd = RunCrowd(Fps, Seconds, Seed);
			Out.Spacing = FMath::Min(Out.Spacing, Crowd.Spacing);
			Out.Restlessness += Crowd.Restlessness / Seeds;
		}
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeFrameRateTest, "Hordespill.Horde.SprerSegLiktVedAlleBildefrekvenser", HordeSimTest::Flags)
bool FHordeFrameRateTest::RunTest(const FString& Parameters)
{
	// 0,1 s er midt i utskyvingen, der for mange eller for faa dytt per sekund vises best.
	// 5 % rommer at stegene ikke er noeyaktig like lange. Uten tidsjustering er avviket 11-21 %.
	const HordeSimTest::FCrowd Reference = HordeSimTest::RunCrowd(300, 0.1f);
	for (const int32 Fps : { 30, 60, 120, 500 })
	{
		const HordeSimTest::FCrowd Crowd = HordeSimTest::RunCrowd(Fps, 0.1f);
		AddInfo(FString::Printf(TEXT("SPREDNING %d FPS: %.1f cm mot %.1f ved 300"), Fps, Crowd.Spread, Reference.Spread));
		TestTrue(FString::Printf(TEXT("Lik spredning ved %d FPS"), Fps), FMath::Abs(Crowd.Spread / Reference.Spread - 1.f) < 0.05f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeCalmTest, "Hordespill.Horde.KlumperOgRisterIkkeVedNoenBildefrekvens", HordeSimTest::Flags)
bool FHordeCalmTest::RunTest(const FString& Parameters)
{
	const HordeSimTest::FCrowd Reference = HordeSimTest::RunCrowds(300, 6.f);
	for (const int32 Fps : { 30, 60, 120, 500 })
	{
		const HordeSimTest::FCrowd Crowd = HordeSimTest::RunCrowds(Fps, 6.f);
		AddInfo(FString::Printf(TEXT("RO %d FPS: avstand %.2f mot %.2f, uro %.1f cm/s mot %.1f"), Fps, Crowd.Spacing, Reference.Spacing, Crowd.Restlessness, Reference.Restlessness));
		TestTrue(FString::Printf(TEXT("Klumper seg ikke ved %d FPS"), Fps), Crowd.Spacing > Reference.Spacing - 0.1f);
		TestTrue(FString::Printf(TEXT("Rister ikke ved %d FPS"), Fps), Crowd.Restlessness < Reference.Restlessness * 1.25f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHordeStressTest, "Hordespill.Horde.ToTusenErStabile", HordeSimTest::Flags)
bool FHordeStressTest::RunTest(const FString& Parameters)
{
	FHordeSim Sim(13);
	Sim.SetPopulation(Hordespill::MaxEnemies + 500, HordeSimTest::Center);
	TestEqual(TEXT("Klemt til maks"), Sim.GetAliveCount(), Hordespill::MaxEnemies);
	TestFalse(TEXT("Fullt"), Sim.AddEnemy(HordeSimTest::Center));

	// Ujevn bildetid, ogsaa store hakk, med spilleren i ring og stadige drap og paafyll.
	FRandomStream Random(3);
	bool bInside = true;
	bool bSlotsValid = true;
	FVector2f Player = HordeSimTest::Center;
	for (int32 Index = 0; Index < 600; ++Index)
	{
		const float Delta = Index % 50 == 0 ? 2.f : static_cast<float>(Random.FRandRange(0.002, 0.05));
		Player = FVector2f(FMath::Cos(Index * 0.02f), FMath::Sin(Index * 0.02f)) * 1200.f;
		for (int32 Shot = 0; Shot < 5; ++Shot)
		{
			const float Angle = Random.FRand() * UE_TWO_PI;
			Sim.HitAlongSegment(Player, Player + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * 1500.f, 34.f, 12.f, 600.f);
		}
		Sim.SetPopulation(Hordespill::MaxEnemies, Player);
		Sim.Step(Delta, Player, true);
		bInside &= HordeSimTest::AllInsideArena(Sim);
	}
	TArray<bool> Taken;
	Taken.Init(false, FHordeSim::MaxSlots);
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		if (!Sim.IsAlive(Index)) { continue; }
		const int32 Slot = Sim.GetState(Index).Slot;
		if (!Taken.IsValidIndex(Slot) || Taken[Slot]) { bSlotsValid = false; break; }
		Taken[Slot] = true;
	}
	TestTrue(TEXT("Alle har gyldig posisjon"), bInside);
	TestTrue(TEXT("Hver fiende har sin egen tegneplass"), bSlotsValid);
	TestEqual(TEXT("Bestanden holdes"), Sim.GetAliveCount(), Hordespill::MaxEnemies);
	TestTrue(TEXT("Noen ble drept"), Sim.GetKillCount() > 0);

	const int64 KillsBefore = Sim.GetKillCount();
	Sim.Step(0.f, Player, true);
	Sim.Step(-1.f, Player, true);
	TestTrue(TEXT("Null og negativ tid er ufarlig"), HordeSimTest::AllInsideArena(Sim) && Sim.GetKillCount() == KillsBefore);
	return true;
}

#endif
