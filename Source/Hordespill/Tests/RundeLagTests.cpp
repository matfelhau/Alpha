#include "../HordeSim.h"
#include "../Meny/Lag/LagRegler.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace RundeLagTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRekkeTest, "Hordespill.Lag.RekkenLeverMellomDrap", RundeLagTest::Flags)
bool FRekkeTest::RunTest(const FString&)
{
	FDrapsrekke Streak;
	Streak.Update(1.f, 6);
	TestEqual(TEXT("Seks drap"), Streak.GetCount(), 6);
	TestEqual(TEXT("For kort til aa vises"), Streak.GetShown(), 0.f);
	Streak.Update(1.f + 0.9f * FDrapsrekke::Window, 12);
	TestEqual(TEXT("Fortsetter innen fristen"), Streak.GetCount(), 12);
	TestEqual(TEXT("Vises"), Streak.GetShown(), 1.f);
	const float Last = 1.f + 0.9f * FDrapsrekke::Window;
	Streak.Update(Last + 0.5f * FDrapsrekke::Window, 12);
	TestTrue(TEXT("Halve tiden er igjen"), FMath::IsNearlyEqual(Streak.GetLeft(), 0.5f, 0.01f));
	Streak.Update(Last + 1.1f * FDrapsrekke::Window, 12);
	TestEqual(TEXT("Rekken er over"), Streak.GetCount(), 0);
	TestEqual(TEXT("Tallet staar mens den toner ut"), Streak.GetShownCount(), 12);
	Streak.Update(Last + 3.f * FDrapsrekke::Window, 15);
	TestEqual(TEXT("Et drap etter pausen begynner paa nytt"), Streak.GetCount(), 3);
	TestEqual(TEXT("Den beste huskes"), Streak.GetBest(), 12);
	Streak.Update(0.1f, 0);
	TestEqual(TEXT("Ny runde begynner paa null"), Streak.GetBest(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRekkeLangPauseTest, "Hordespill.Lag.DrapEtterFristenTellerIkkeMed", RundeLagTest::Flags)
bool FRekkeLangPauseTest::RunTest(const FString&)
{
	// Et langt bilde kan hoppe over fristen og faa et nytt drap samtidig.
	FDrapsrekke Streak;
	Streak.Update(1.f, 20);
	Streak.Update(1.f + 2.f * FDrapsrekke::Window, 21);
	TestEqual(TEXT("Den nye rekken er en"), Streak.GetCount(), 1);
	TestEqual(TEXT("Den beste er tjue"), Streak.GetBest(), 20);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNedtellingTest, "Hordespill.Lag.NedtellingEtterPause", RundeLagTest::Flags)
bool FNedtellingTest::RunTest(const FString&)
{
	FNedtelling Count;
	Count.Update(0.1f, true, false, false, true, 5.f);
	TestFalse(TEXT("Ingen nedtelling uten pause"), Count.IsRunning());
	Count.Update(0.1f, true, true, true, true, 5.f);
	TestFalse(TEXT("Ikke mens menyen er oppe"), Count.IsRunning());
	Count.Update(0.1f, true, false, false, true, 5.f);
	TestEqual(TEXT("Begynner paa tre"), Count.GetNumber(), 3);
	Count.Update(FNedtelling::StepSeconds * 1.5f, true, false, false, true, 5.f);
	TestEqual(TEXT("To"), Count.GetNumber(), 2);
	TestTrue(TEXT("Halve tallet igjen"), FMath::IsNearlyEqual(Count.GetFraction(), 0.5f, 0.01f));
	Count.Update(0.1f, true, true, true, true, 5.f);
	TestFalse(TEXT("En ny pause stopper den"), Count.IsRunning());
	Count.Update(0.1f, true, false, false, true, 5.f);
	TestEqual(TEXT("Og den begynner forfra"), Count.GetNumber(), 3);
	for (int32 Step = 0; Step < 20; ++Step) { Count.Update(0.1f, true, false, false, true, 5.f); }
	TestFalse(TEXT("Ferdig"), Count.IsRunning());

	Count.Update(0.1f, true, true, true, true, 60.f);
	Count.Update(0.1f, true, false, false, true, 0.f);
	TestFalse(TEXT("Restart fra pausen telles ikke ned"), Count.IsRunning());
	Count.Update(0.1f, true, true, true, true, 3.f);
	Count.Update(0.1f, true, false, false, false, 3.f);
	TestFalse(TEXT("Tilbake til hovedmenyen"), Count.IsRunning());
	Count.Update(0.1f, false, true, true, true, 3.f);
	Count.Update(0.1f, false, false, false, true, 3.f);
	TestFalse(TEXT("Slaatt av"), Count.IsRunning());

	Count.Update(0.1f, true, true, false, true, 8.f);
	Count.Update(0.1f, true, false, false, true, 8.f);
	TestFalse(TEXT("Rett videre etter kortene og kisten"), Count.IsRunning());
	Count.Update(0.1f, true, true, false, true, 9.f);
	Count.Update(0.1f, true, true, true, true, 9.f);
	Count.Update(0.1f, true, true, false, true, 9.f);
	Count.Update(0.1f, true, false, false, true, 9.f);
	TestFalse(TEXT("Ogsaa om pausen var oppe midt i valget"), Count.IsRunning());
	Count.Update(0.1f, true, true, true, true, 9.f);
	Count.Update(0.1f, true, false, false, true, 9.f);
	TestTrue(TEXT("Men pausen telles ned"), Count.IsRunning());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlukklisteTest, "Hordespill.Lag.LikeTingSlaasSammen", RundeLagTest::Flags)
bool FPlukklisteTest::RunTest(const FString&)
{
	FPlukkliste List;
	List.Add(EPlukk::Exp, 3);
	List.Add(EPlukk::Health, 12);
	List.Add(EPlukk::Exp, 4);
	TestEqual(TEXT("To rader"), List.GetRows().Num(), 2);
	TestEqual(TEXT("EXP er lagt sammen"), List.GetRows()[0].Amount, 7);

	// EXP hele tiden: raden begynner forfra i stedet for aa telle resten av runden.
	int32 Highest = 0;
	for (int32 Step = 0; Step < 300; ++Step)
	{
		List.Add(EPlukk::Exp, 1);
		List.Step(0.1f);
		for (const FPlukkrad& Row : List.GetRows()) { Highest = FMath::Max(Highest, Row.Amount); }
		TestTrue(TEXT("Aldri flere enn det er plass til"), List.GetRows().Num() <= FPlukkliste::MaxRows);
	}
	TestTrue(TEXT("Raden begynner forfra"), Highest < 80);
	for (int32 Step = 0; Step < 40; ++Step) { List.Step(0.1f); }
	TestEqual(TEXT("Alt toner ut"), List.GetRows().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKartTest, "Hordespill.Lag.KartetFoelgerKameraet", RundeLagTest::Flags)
bool FKartTest::RunTest(const FString&)
{
	FHordeKart Map;
	const FVector2f Player(400.f, -300.f);
	Map.Begin(Player, 0.f);
	const FVector2f Ahead = Map.GetPlace(Player + FVector2f(1000.f, 0.f));
	TestTrue(TEXT("Framover er opp"), Ahead.Y < -0.3f && FMath::Abs(Ahead.X) < 0.01f);
	const FVector2f Side = Map.GetPlace(Player + FVector2f(0.f, 1000.f));
	TestTrue(TEXT("Hoeyre er hoeyre"), Side.X > 0.3f && FMath::Abs(Side.Y) < 0.01f);
	const FVector2f Far = Map.GetPlace(Player + FVector2f(9000.f, 9000.f));
	TestTrue(TEXT("Det som er langt unna, ligger paa kanten"), FMath::IsNearlyEqual(FMath::Abs(Far.X) + FMath::Abs(Far.Y), 1.f, 0.001f));
	Map.Begin(Player, UE_HALF_PI);
	const FVector2f Turned = Map.GetPlace(Player + FVector2f(0.f, 1000.f));
	TestTrue(TEXT("Snus kameraet, snus kartet"), Turned.Y < -0.3f && FMath::Abs(Turned.X) < 0.01f);

	// Flekken skal ligge der merket for samme sted ligger.
	const FVector2f Crowd = Player + FVector2f(700.f, 500.f);
	Map.Add(Crowd, 40);
	const FVector2f Wanted = Map.GetPlace(Crowd);
	float Darkest = 0.f;
	FVector2f Found(0.f, 0.f);
	for (int32 Y = 0; Y < FHordeKart::Side; ++Y)
	{
		for (int32 X = 0; X < FHordeKart::Side; ++X)
		{
			if (Map.GetShade(X, Y) <= Darkest) { continue; }
			Darkest = Map.GetShade(X, Y);
			Found = FHordeKart::GetPoint(X, Y);
		}
	}
	TestTrue(TEXT("Mange fiender er moerkt"), Darkest > 0.9f);
	TestTrue(TEXT("Paa rett sted"), FVector2f::Distance(Found, Wanted) < 0.1f);
	Map.Add(Player + FVector2f(50000.f, 0.f), 40);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKartHordeTest, "Hordespill.Lag.KartetTellerHeleHorden", RundeLagTest::Flags)
bool FKartHordeTest::RunTest(const FString&)
{
	FHordeSim Sim;
	Sim.Reset(7);
	const FVector2f Player(0.f, 0.f);
	Sim.SetPopulation(1000, Player, true);
	int32 Total = 0;
	int32 Visits = 0;
	Sim.VisitCrowd([&](const FVector2f& Where, int32 Count)
	{
		Total += Count;
		++Visits;
		TestTrue(TEXT("Innenfor arenaen"), FMath::Abs(Where.X) <= Hordespill::ArenaHalfSize + 110.f && FMath::Abs(Where.Y) <= Hordespill::ArenaHalfSize + 110.f);
	});
	TestEqual(TEXT("Alle er med"), Total, Sim.GetAliveCount());
	TestTrue(TEXT("Ruter, ikke en og en"), Visits < Total);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReplikkTest, "Hordespill.Lag.FigurenSnakkerIkkeHeleTiden", RundeLagTest::Flags)
bool FReplikkTest::RunTest(const FString&)
{
	FReplikkstyring Voice;
	TestTrue(TEXT("Den foerste kommer"), Voice.Ask(EReplikk::LowHealth, 20.f));
	TestTrue(TEXT("Vises"), Voice.GetShown(22.f) == 1.f);
	TestEqual(TEXT("Og er borte igjen"), Voice.GetShown(20.f + FReplikkstyring::ShownSeconds + 0.1f), 0.f);
	TestFalse(TEXT("For tett"), Voice.Ask(EReplikk::BossFalls, 25.f));
	TestTrue(TEXT("Bossen venter ikke"), Voice.Ask(EReplikk::BossComes, 25.f));
	TestFalse(TEXT("Lite liv maa vente lenger"), Voice.Ask(EReplikk::LowHealth, 50.f));
	TestTrue(TEXT("Men kommer igjen"), Voice.Ask(EReplikk::LowHealth, 70.f));
	TestEqual(TEXT("Med en ny setning"), Voice.GetTurn(), 1);

	for (const TCHAR* Figure : { TEXT("aurora"), TEXT("lyric"), TEXT("juniper"), TEXT("ukjent") })
	{
		for (int32 Event = 0; Event < static_cast<int32>(EReplikk::Count); ++Event)
		{
			const FString First = RundeReplikker::Get(Figure, static_cast<EReplikk>(Event), 0);
			const FString Second = RundeReplikker::Get(Figure, static_cast<EReplikk>(Event), 1);
			TestTrue(TEXT("Har noe aa si"), First.Len() > 0 && Second.Len() > 0);
			TestTrue(TEXT("To ulike setninger"), First != Second);
		}
	}
	return true;
}

#endif
