#include "../CrushedRules.h"
#include "../HordeSim.h"

#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace CrushedTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	void Crush(FHordeSim& Sim)
	{
		for (int32 Index = 0; Index < Sim.Num(); ++Index) { Sim.ApplyEffect(Index, EHordeEffect::Crushed); }
	}

	/** Tolv fiender spredt i en ring rundt Center. */
	void AddRing(FHordeSim& Sim, const FVector2f& Center, float Radius)
	{
		for (int32 Index = 0; Index < 12; ++Index)
		{
			const float Angle = UE_TWO_PI * static_cast<float>(Index) / 12.f;
			Sim.AddEnemy(Center + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
		}
	}

	/** Gjennomsnittlig avstand til midten av dem alle. */
	float GetSpread(const FHordeSim& Sim)
	{
		FVector2f Middle(0.f, 0.f);
		for (int32 Index = 0; Index < Sim.Num(); ++Index) { Middle += Sim.GetPosition(Index); }
		Middle *= 1.f / static_cast<float>(Sim.Num());
		float Sum = 0.f;
		for (int32 Index = 0; Index < Sim.Num(); ++Index) { Sum += FMath::Sqrt(FVector2f::DistSquared(Sim.GetPosition(Index), Middle)); }
		return Sum / static_cast<float>(Sim.Num());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrushedBonusTest, "Hordespill.Crushed.MerSkadeIKlynge", CrushedTest::Flags)
bool FCrushedBonusTest::RunTest(const FString& Parameters)
{
	using namespace CrushedRules;
	TestEqual(TEXT("Alene: ingen ekstra skade"), GetDamageFactor(0, 1.f), 1.f);
	TestTrue(TEXT("Flere naboer gir mer"), GetDamageFactor(3, 1.f) > GetDamageFactor(1, 1.f));
	TestEqual(TEXT("Taket paa naboer"), GetDamageFactor(50, 1.f), GetDamageFactor(MaxNeighbours, 1.f));
	TestEqual(TEXT("Taket med kort"), GetDamageFactor(50, 100.f), 1.f + MaxBonus);

	using namespace CrushedTest;
	auto DamageTo = [](int32 Neighbours, bool bCrush)
	{
		FHordeSim Sim(1);
		Sim.AddEnemy(FVector2f(1000.f, 0.f));
		for (int32 Index = 0; Index < Neighbours; ++Index) { Sim.AddEnemy(FVector2f(1000.f, Index == 0 ? 90.f : -90.f)); }
		if (bCrush) { Crush(Sim); }
		Sim.Step(1.f / 60.f, FVector2f(-2500.f, 0.f), true);
		const float Before = Sim.GetState(0).Health;
		const FVector2f Point = Sim.GetPosition(0);
		Sim.HitAlongSegment(Point, Point, 1.f, 4.f, 0.f, EHordeEffect::None);
		return Before - Sim.GetState(0).Health;
	};
	TestEqual(TEXT("To knuste naboer"), DamageTo(2, true), 4.f * GetDamageFactor(2, 1.f), 0.001f);
	TestEqual(TEXT("Knust, men alene"), DamageTo(0, true), 4.f, 0.001f);
	TestEqual(TEXT("Klynge uten effekten"), DamageTo(2, false), 4.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrushedNeighbourTest, "Hordespill.Crushed.NaboerTellerLiktOveralt", CrushedTest::Flags)
bool FCrushedNeighbourTest::RunTest(const FString& Parameters)
{
	// Om begge har Wanted naboer naar avstanden er Share av rekkevidden.
	auto BothHave = [](int32 Wanted, EHordeKind Kind, int32 Seed, const FVector2f& From, const FVector2f& Direction, float Share)
	{
		FHordeSim Measure(Seed);
		Measure.AddEnemy(From, Kind);
		Measure.AddEnemy(From);
		const float Apart = (Measure.GetRadius(0) + Measure.GetRadius(1)) * CrushedRules::NeighbourReach * Share;
		FHordeSim Sim(Seed);
		Sim.AddEnemy(From, Kind);
		Sim.AddEnemy(From + Direction * Apart);
		CrushedTest::Crush(Sim);
		Sim.Step(1.f / 60.f, FVector2f(-2500.f, 0.f), true);
		return Sim.GetEffects(0).Crowd == Wanted && Sim.GetEffects(1).Crowd == Wanted;
	};
	for (const EHordeKind Kind : { EHordeKind::Gloamling, EHordeKind::Bellwether })
	{
		int32 Near = 0;
		int32 Far = 0;
		int32 Tried = 0;
		for (int32 Seed = 1; Seed <= 40; ++Seed)
		{
			// Over hele bredden av en rute, saa paret havner paa begge sider av grensene.
			for (float Shift = 0.f; Shift < 120.f; Shift += 10.f)
			{
				for (const FVector2f& Direction : { FVector2f(1.f, 0.f), FVector2f(0.f, 1.f) })
				{
					const FVector2f From(600.f + Shift, 600.f + Shift);
					++Tried;
					Near += BothHave(1, Kind, Seed, From, Direction, 0.99f) ? 1 : 0;
					Far += BothHave(0, Kind, Seed, From, Direction, 1.01f) ? 1 : 0;
				}
			}
		}
		TestEqual(TEXT("Innenfor teller begge veier"), Near, Tried);
		TestEqual(TEXT("Utenfor teller ingen"), Far, Tried);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrushedPullTest, "Hordespill.Crushed.DrasSammenVedAlleBildefrekvenser", CrushedTest::Flags)
bool FCrushedPullTest::RunTest(const FString& Parameters)
{
	using namespace CrushedTest;
	auto Spread = [](bool bCrush, float Fps)
	{
		FHordeSim Sim(1);
		AddRing(Sim, FVector2f(1200.f, 0.f), 320.f);
		if (bCrush) { Crush(Sim); }
		for (int32 Index = 0; Index < FMath::RoundToInt(1.5f * Fps); ++Index) { Sim.Step(1.f / Fps, FVector2f(-2500.f, 0.f), true); }
		return GetSpread(Sim);
	};
	const float Pulled = Spread(true, 60.f);
	TestTrue(TEXT("Klart tettere enn uten"), Pulled < 0.75f * Spread(false, 60.f));
	for (const float Fps : { 30.f, 144.f, 300.f }) { TestEqual(FString::Printf(TEXT("Like tett ved %.0f FPS"), Fps), Spread(true, Fps), Pulled, 0.1f * Pulled); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrushedPlayerTest, "Hordespill.Crushed.DrasAldriMotSpillerenOgIkkeBosser", CrushedTest::Flags)
bool FCrushedPlayerTest::RunTest(const FString& Parameters)
{
	using namespace CrushedTest;
	const FVector2f Player(0.f, 0.f);
	FGravityField Field;
	Field.Reset();
	TArray<FVector2f> Places;
	for (int32 Index = 0; Index < 40; ++Index)
	{
		const float Angle = static_cast<float>(Index) * 2.4f;
		Places.Add(FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * (90.f + 14.f * static_cast<float>(Index)));
		Field.Add(Places.Last());
	}
	for (const FVector2f& Place : Places)
	{
		const FVector2f Pull = Field.GetPull(Place, Player);
		TestTrue(TEXT("Ikke naermere spilleren"), Pull.X * Place.X + Pull.Y * Place.Y > -0.01f * Hordespill::ArenaHalfSize);
		TestTrue(TEXT("Aldri fortere enn taket"), Pull.SizeSquared() <= FMath::Square(CrushedRules::PullSpeed + 0.01f));
	}
	FGravityField Alone;
	Alone.Reset();
	Alone.Add(FVector2f(500.f, 0.f));
	TestTrue(TEXT("Alene: ikke noe drag"), Alone.GetPull(FVector2f(500.f, 0.f), Player).SizeSquared() == 0.f);

	auto BossPlace = [](bool bCrush)
	{
		FHordeSim Sim(1);
		Sim.AddEnemy(FVector2f(1200.f, 0.f), EHordeKind::Bellwether);
		AddRing(Sim, FVector2f(1200.f, 600.f), 200.f);
		if (bCrush) { Crush(Sim); }
		for (int32 Index = 0; Index < 60; ++Index) { Sim.Step(1.f / 60.f, FVector2f(-2500.f, 0.f), true); }
		return Sim.GetPosition(0);
	};
	TestTrue(TEXT("Bossen gaar som foer"), FVector2f::DistSquared(BossPlace(true), BossPlace(false)) < 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCrushedCrowdTest, "Hordespill.Crushed.SlipperTakOgTaalerFullHorde", CrushedTest::Flags)
bool FCrushedCrowdTest::RunTest(const FString& Parameters)
{
	using namespace CrushedTest;
	auto Measure = [this](bool bCrush)
	{
		FHordeSim Sim(1);
		for (int32 Index = 0; Index < 1000; ++Index) { Sim.AddEnemy(FVector2f((Index % 40) * 120.f - 2400.f, (Index / 40) * 120.f - 1500.f)); }
		if (bCrush) { Crush(Sim); }
		const double Start = FPlatformTime::Seconds();
		for (int32 Index = 0; Index < 120; ++Index) { Sim.Step(1.f / 60.f, FVector2f(0.f, 0.f), true); }
		const double Cost = (FPlatformTime::Seconds() - Start) * 1000.0 / 120.0;
		for (int32 Index = 0; Index < Sim.Num(); ++Index)
		{
			const float Reach = Hordespill::PlayerRadius + Sim.GetRadius(Index) - 1.f;
			if (!TestTrue(TEXT("Ingen inne i spilleren"), Sim.GetPosition(Index).SizeSquared() >= Reach * Reach)) { break; }
		}
		return Cost;
	};
	const double Without = Measure(false);
	const double With = Measure(true);
	AddInfo(FString::Printf(TEXT("YTELSE 1000: %.3f ms per bilde uten, %.3f ms med Crushed"), Without, With));
	// Romslig, for maskinen kan vaere opptatt med annet.
	TestTrue(TEXT("Koster lite ekstra"), With < 2.0 * Without + 0.5);

	FHordeSim Sim(1);
	AddRing(Sim, FVector2f(1000.f, 0.f), 100.f);
	Crush(Sim);
	for (int32 Index = 0; Index < FMath::RoundToInt((CrushedRules::Time + 0.1f) * 60.f); ++Index) { Sim.Step(1.f / 60.f, FVector2f(-2500.f, 0.f), true); }
	TestFalse(TEXT("Slipper etter tiden"), Sim.HasEffect(0, EHordeEffect::Crushed));
	TestEqual(TEXT("Ingen naboer teller lenger"), Sim.GetEffects(0).Crowd, 0);
	return true;
}

#endif
