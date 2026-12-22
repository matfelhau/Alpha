#include "../HordeSim.h"
#include "../HordespillTypes.h"
#include "../Lyd/LydRegler.h"
#include "../Meny/Lag/NaerBom.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace NaerBomTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	/** Fra midten av henne til midten av fienden naar de treffer. */
	constexpr float Touch = 90.f;

	/** Loeper rett fram langs X, forbi fiender som staar stille. Gir antallet. */
	int32 Run(FNaerBom& Rules, TConstArrayView<FVector2f> Enemies, float Fps, float Speed = 600.f, float Length = 1200.f)
	{
		int32 Count = 0;
		for (float X = 0.f; X < Length; X += Speed / Fps)
		{
			TArray<FNaerFiende> Near;
			for (int32 Index = 0; Index < Enemies.Num(); ++Index)
			{
				const float Gap = FVector2f::Distance(Enemies[Index], FVector2f(X, 0.f)) - Touch;
				if (Gap <= FNaerBom::Search) { Near.Add({ static_cast<uint32>(Index), Enemies[Index], Gap }); }
			}
			Count += Rules.Update(1.f / Fps, FVector2f(X, 0.f), false, Near);
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNaerBomForbiTest, "Hordespill.NaerBom.SaaVidtForbiTellerEnGang", NaerBomTest::Flags)
bool FNaerBomForbiTest::RunTest(const FString&)
{
	using namespace NaerBomTest;
	for (const float Fps : { 20.f, 60.f, 144.f })
	{
		FNaerBom Rules;
		TestEqual(TEXT("Naer"), Run(Rules, { FVector2f(500.f, Touch + 20.f) }, Fps), 1);
		TestTrue(TEXT("Paa den siden den var"), Rules.GetSide().Y > 0.9f);
		Rules.Reset();
		TestEqual(TEXT("For langt unna"), Run(Rules, { FVector2f(500.f, Touch + FNaerBom::Margin + 15.f) }, Fps), 0);
		Rules.Reset();
		TestEqual(TEXT("Rett i den"), Run(Rules, { FVector2f(500.f, Touch - 30.f) }, Fps), 0);
		Rules.Reset();
		TestEqual(TEXT("Hun lunter"), Run(Rules, { FVector2f(500.f, Touch + 20.f) }, Fps, 150.f), 0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNaerBomRekkeTest, "Hordespill.NaerBom.RekkenStigerOgBrytes", NaerBomTest::Flags)
bool FNaerBomRekkeTest::RunTest(const FString&)
{
	using namespace NaerBomTest;
	FNaerBom Rules;
	TestEqual(TEXT("Tre paa rad"), Run(Rules, { FVector2f(300.f, Touch + 10.f), FVector2f(600.f, -Touch - 10.f), FVector2f(900.f, Touch + 10.f) }, 60.f), 3);
	TestEqual(TEXT("Rekken"), Rules.GetChain(), 3);
	TestTrue(TEXT("Teksten vises"), Rules.GetTextShown() > 0.f);
	FNaerBom Hurt = Rules;
	Hurt.Update(0.01f, FVector2f(1200.f, 0.f), true, {});
	TestEqual(TEXT("Et treff bryter rekken"), Hurt.GetChain(), 0);
	for (int32 Step = 0; Step < 120; ++Step) { Rules.Update(1.f / 60.f, FVector2f(1200.f, 0.f), false, {}); }
	TestEqual(TEXT("Det gjoer tiden ogsaa"), Rules.GetChain(), 0);
	TestEqual(TEXT("Glimtet er borte"), Rules.GetGlint(), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNaerBomSnuTest, "Hordespill.NaerBom.SnuOgFlyttTellerIkke", NaerBomTest::Flags)
bool FNaerBomSnuTest::RunTest(const FString&)
{
	using namespace NaerBomTest;
	FNaerBom Rules;
	const float Step = 10.f;
	const FNaerFiende Enemy{ 1, FVector2f(300.f, 0.f), 0.f };
	int32 Count = 0;
	auto At = [&](float X)
	{
		FNaerFiende Now = Enemy;
		Now.Gap = FMath::Abs(Enemy.Position.X - X) - Touch;
		Count += Rules.Update(1.f / 60.f, FVector2f(X, 0.f), false, MakeArrayView(&Now, 1));
	};
	float X = 100.f;
	for (; X < 190.f; X += Step) { At(X); }
	for (; X > 100.f; X -= Step) { At(X); }
	TestEqual(TEXT("Hun snudde foran den"), Count, 0);
	Rules.Reset();
	At(100.f);
	At(500.f);
	TestEqual(TEXT("Flyttet forbi"), Count, 0);
	// En fiende som loeper forbi henne, er ikke hennes fortjeneste.
	FNaerBom Still;
	for (int32 Index = 0; Index < 60; ++Index)
	{
		const FVector2f Where(-300.f + 10.f * Index, Touch + 10.f);
		const FNaerFiende Now{ 2, Where, Where.Size() - Touch };
		Count += Still.Update(1.f / 60.f, FVector2f(0.f, 0.f), false, MakeArrayView(&Now, 1));
	}
	TestEqual(TEXT("Hun staar stille"), Count, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNaerBomSokTest, "Hordespill.NaerBom.SoeketFinnerDeNaere", NaerBomTest::Flags)
bool FNaerBomSokTest::RunTest(const FString&)
{
	FHordeSim Sim;
	const float Reach = Hordespill::PlayerRadius + 10.f + EnemyKinds::Get(EHordeKind::Gloamling).Radius;
	Sim.AddEnemy(FVector2f(Reach + 30.f, 0.f));
	Sim.AddEnemy(FVector2f(0.f, Reach + FNaerBom::Search + 40.f));
	int32 Found = 0;
	float Gap = 0.f;
	Sim.VisitNear(FVector2f(0.f, 0.f), FNaerBom::Search, [&](int32, float Distance)
	{
		++Found;
		Gap = Distance;
	});
	TestEqual(TEXT("Bare den naere"), Found, 1);
	TestTrue(TEXT("Avstanden er fram til beroering"), FMath::IsNearlyEqual(Gap, 30.f, 6.f));
	TestEqual(TEXT("Den treffer henne ikke ennaa"), Sim.FindTouching(FVector2f(0.f, 0.f)), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNaerBomTonenTest, "Hordespill.NaerBom.TonenStigerMedRekken", NaerBomTest::Flags)
bool FNaerBomTonenTest::RunTest(const FString&)
{
	FLydRegler Rules;
	FLydAvspilling Out;
	float Before = 0.f;
	for (int32 Chain = 1; Chain <= 6; ++Chain)
	{
		TestTrue(TEXT("Spilles"), Rules.Request(ELyd::NearMiss, Chain, Chain, 0.3f, Out));
		TestTrue(TEXT("Hoeyere enn den forrige"), Out.Pitch > Before);
		Before = Out.Pitch;
	}
	TestTrue(TEXT("Stopper en oktav opp"), Rules.Request(ELyd::NearMiss, 20.0, 500, 0.3f, Out) && FMath::IsNearlyEqual(Out.Pitch, 2.f, 0.001f));
	return true;
}

#endif
