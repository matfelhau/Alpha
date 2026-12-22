#include "../Meny/MenyFlyt.h"
#include "../Meny/RundeBygg.h"
#include "../Meny/RundeGraf.h"
#include "../Meny/RundeLogg.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace RundeLoggTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	int32 Sum(const TArray<FRundeStolpe>& Bars)
	{
		int32 Kills = 0;
		for (const FRundeStolpe& Bar : Bars) { Kills += Bar.Kills; }
		return Kills;
	}

	/** Dekker hele runden uten hull. */
	bool IsWhole(const TArray<FRundeStolpe>& Bars, float Time)
	{
		float At = 0.f;
		for (const FRundeStolpe& Bar : Bars)
		{
			if (Bar.From != At || Bar.To <= Bar.From) { return false; }
			At = Bar.To;
		}
		return At == Time;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeLoggDrapTest, "Hordespill.Runde.LoggDrap", RundeLoggTest::Flags)
bool FRundeLoggDrapTest::RunTest(const FString&)
{
	using namespace RundeLoggTest;
	FRundeLogg Log;
	TestEqual(TEXT("Ingen stolper foer runden er i gang"), Log.GetKills(24).Num(), 0);
	// To drap i sekundet i ett minutt, saa ti i sekundet.
	int32 Kills = 0;
	for (int32 Second = 1; Second <= 120; ++Second)
	{
		Kills += Second <= 60 ? 2 : 10;
		Log.Update(Second, Kills, FVector2f(0.f, 0.f), FString());
	}
	const TArray<FRundeStolpe> Bars = Log.GetKills(24);
	TestEqual(TEXT("Alle drapene er med"), Sum(Bars), Kills);
	TestTrue(TEXT("Hele runden er med"), IsWhole(Bars, 120.f) && Bars.Num() <= 24);
	TestEqual(TEXT("Farten midt i foerste minutt"), Bars[Bars.Num() / 4].GetPerMinute(), 120.f, 0.1f);
	TestEqual(TEXT("Farten midt i andre minutt"), Bars[Bars.Num() * 3 / 4].GetPerMinute(), 600.f, 0.1f);

	for (const float End : { 0.4f, 5.f, 7.4f, 61.f, 122.6f, 733.3f, 5000.f })
	{
		FRundeLogg Other;
		for (float Time = 0.1f; Time < End; Time += 0.7f) { Other.Update(Time, FMath::FloorToInt32(Time * 3.f), FVector2f(0.f, 0.f), FString()); }
		Other.Finish(End, 20000);
		const TArray<FRundeStolpe> Parts = Other.GetKills(24);
		TestEqual(FString::Printf(TEXT("Alle drapene etter %.1f s"), End), Sum(Parts), 20000);
		TestTrue(FString::Printf(TEXT("Hele runden etter %.1f s"), End), IsWhole(Parts, End) && Parts.Num() <= 24);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeLoggBossTest, "Hordespill.Runde.LoggBosser", RundeLoggTest::Flags)
bool FRundeLoggBossTest::RunTest(const FString&)
{
	FRundeLogg Log;
	const FVector2f Place(0.f, 0.f);
	Log.Update(10.f, 0, Place, FString());
	Log.Update(20.f, 0, Place, TEXT("Ram"));
	Log.Update(30.f, 0, Place, TEXT("Ram"));
	Log.Update(50.f, 1, Place, FString());
	Log.Update(60.f, 1, Place, TEXT("Moth"));
	Log.Update(70.f, 1, Place, TEXT("Moth"));
	Log.Finish(75.f, 1);
	if (!TestEqual(TEXT("To kamper"), Log.GetBosses().Num(), 2)) { return false; }
	const FRundeBosskamp& Ram = Log.GetBosses()[0];
	TestTrue(TEXT("Den foerste ble slaatt"), Ram.bDefeated && Ram.Name == TEXT("Ram"));
	TestEqual(TEXT("Kampen varte i 30 sekunder"), Ram.To - Ram.From, 30.f);
	const FRundeBosskamp& Moth = Log.GetBosses()[1];
	TestFalse(TEXT("Spilleren doede foer den andre"), Moth.bDefeated);
	TestEqual(TEXT("Kampen varer til runden er over"), Moth.To, 75.f);

	FRundeLogg Pair;
	Pair.Update(20.f, 0, Place, TEXT("Ram"));
	Pair.Update(30.f, 0, Place, TEXT("Moth"));
	Pair.Update(45.f, 1, Place, FString());
	if (!TestEqual(TEXT("To samtidig blir to kamper"), Pair.GetBosses().Num(), 2)) { return false; }
	TestTrue(TEXT("Den som falt foerst"), Pair.GetBosses()[0].bDefeated && Pair.GetBosses()[0].To == 30.f);
	TestTrue(TEXT("og den siste"), Pair.GetBosses()[1].bDefeated && Pair.GetBosses()[1].To == 45.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeLoggNyTest, "Hordespill.Runde.LoggNyRunde", RundeLoggTest::Flags)
bool FRundeLoggNyTest::RunTest(const FString&)
{
	FRundeLogg Log;
	Log.Reset();
	TestEqual(TEXT("Ingen forrige runde"), Log.GetPreviousTime(), 0.f);
	Log.Update(1.f, 0, FVector2f(0.f, 0.f), FString());
	Log.Update(2.f, 3, FVector2f(300.f, 400.f), TEXT("Ram"));
	Log.AddHit();
	Log.AddPick(TEXT("Power"), 5, false);
	TestEqual(TEXT("Meter"), Log.GetDistance(), 5.f, 0.001f);
	TestEqual(TEXT("Kortet har tiden det ble tatt"), Log.GetPicks()[0].Time, 2.f);
	Log.Finish(90.f, 4);
	Log.Update(100.f, 9, FVector2f(0.f, 0.f), FString());
	TestTrue(TEXT("Ingenting telles etter doeden"), Log.GetTime() == 90.f && Log.GetHits() == 1);

	Log.Reset();
	TestTrue(TEXT("Alt er tomt"), Log.GetTime() == 0.f && Log.GetHits() == 0 && Log.GetDistance() == 0.f && Log.GetPicks().Num() == 0 && Log.GetBosses().Num() == 0 && Log.GetKills(24).Num() == 0);
	TestEqual(TEXT("Husker den forrige"), Log.GetPreviousTime(), 90.f);
	Log.Update(1.f, 0, FVector2f(5000.f, 0.f), FString());
	TestEqual(TEXT("Flyttingen til start er ikke med"), Log.GetDistance(), 0.f);
	Log.Update(20.f, 0, FVector2f(5000.f, 0.f), FString());
	Log.Reset();
	TestEqual(TEXT("En avbrutt runde teller ikke som den forrige"), Log.GetPreviousTime(), 90.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeGrafTest, "Hordespill.Runde.GrafensMaal", RundeLoggTest::Flags)
bool FRundeGrafTest::RunTest(const FString&)
{
	TestEqual(TEXT("Aldri null"), RundeGraf::GetScaleTop(0.f), 10.f);
	TestEqual(TEXT("Akkurat paa"), RundeGraf::GetScaleTop(500.f), 500.f);
	TestEqual(TEXT("Rett over"), RundeGraf::GetScaleTop(501.f), 1000.f);
	for (const float Time : { 3.f, 79.f, 81.f, 700.f, 3000.f, 20000.f }) { TestTrue(TEXT("Hoeyst aatte merker"), Time / RundeGraf::GetTimeStep(Time) <= 8.f); }

	auto Fits = [](const TArray<float>& Places, float Width, float Gap)
	{
		for (int32 Index = 0; Index < Places.Num(); ++Index)
		{
			if (Places[Index] < -0.01f || Places[Index] > Width + 0.01f) { return false; }
			if (Index > 0 && Places[Index] - Places[Index - 1] < Gap - 0.01f) { return false; }
		}
		return true;
	};
	const TArray<float> Free = RundeGraf::GetPlaces({ 10.f, 200.f }, 500.f, 60.f);
	TestTrue(TEXT("Med god plass staar de paa tiden sin"), Free[0] == 10.f && Free[1] == 200.f);
	TestTrue(TEXT("Tett i starten"), Fits(RundeGraf::GetPlaces({ 0.f, 1.f, 2.f, 400.f }, 500.f, 60.f), 500.f, 60.f));
	TestTrue(TEXT("Tett paa slutten"), Fits(RundeGraf::GetPlaces({ 0.f, 498.f, 499.f, 500.f }, 500.f, 60.f), 500.f, 60.f));
	TArray<float> Many;
	for (int32 Index = 0; Index < 41; ++Index) { Many.Add(500.f); }
	TestTrue(TEXT("For mange staar jevnt"), Fits(RundeGraf::GetPlaces(Many, 500.f, 60.f), 500.f, 12.5f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeByggTest, "Hordespill.Runde.YourBuild", RundeLoggTest::Flags)
bool FRundeByggTest::RunTest(const FString&)
{
	auto Read = [](const FUpgradeFactors& Factors, EHordeUpgrade Taken, int32 Level) { return RundeBygg::GetRows(Factors, [=](EHordeUpgrade Card) { return Card == Taken ? Level : 0; }, EHordeElement::Fire); };
	const TArray<FRundeByggrad> Start = Read(FUpgradeFactors(), EHordeUpgrade::Power, 0);
	TestEqual(TEXT("Ett kort per linje, uten Mend"), Start.Num(), static_cast<int32>(EHordeUpgrade::Count) - 1);
	for (const FRundeByggrad& Row : Start) { TestFalse(TEXT("Ingenting er endret ved start"), Row.IsChanged()); }

	FUpgradeFactors Factors;
	Factors.MaxHealth = 1.4f;
	TArray<FRundeByggrad> Rows = Read(Factors, EHordeUpgrade::Vitality, 2);
	TestEqual(TEXT("Det endrede staar foerst"), Rows[0].Icon, FName(TEXT("Vitality")));
	TestTrue(TEXT("Foer og naa"), Rows[0].Before == TEXT("100") && Rows[0].Now == TEXT("140") && Rows[0].Level == 2);

	// Figurens egne tall er utgangspunktet, ikke noe spilleren har faatt i runden.
	FHordeCharacterStats Tough;
	Tough.Health = 1.25f;
	Tough.MoveSpeed = 0.9f;
	Factors.MaxHealth = 1.25f * 1.4f;
	Factors.MoveSpeed = 0.9f;
	Rows = RundeBygg::GetRows(Factors, [](EHordeUpgrade) { return 0; }, EHordeElement::Fire, Tough);
	TestTrue(TEXT("Fra figurens liv"), Rows[0].Icon == TEXT("Vitality") && Rows[0].Before == TEXT("125") && Rows[0].Now == TEXT("175") && FMath::IsNearlyEqual(Rows[0].Factor, 1.4f, 0.001f));
	const FRundeByggrad* Swift = Rows.FindByPredicate([](const FRundeByggrad& Row) { return Row.Icon == TEXT("Swift"); });
	TestTrue(TEXT("Farten er ikke endret"), Swift && !Swift->IsChanged());

	Factors = FUpgradeFactors();
	Factors.Damage = 1.25f;
	Rows = Read(Factors, EHordeUpgrade::Vitality, 0);
	TestTrue(TEXT("Vaapenet teller uten kort"), Rows[0].Icon == TEXT("Power") && Rows[0].IsChanged() && Rows[0].Level == 0);

	// Hvert element maa vise sin egen effekt, ikke Burning.
	auto Potency = [](EHordeElement Element, float Strength)
	{
		FUpgradeFactors Stronger;
		Stronger.EffectStrength = Strength;
		for (const FRundeByggrad& Row : RundeBygg::GetRows(Stronger, [](EHordeUpgrade) { return 0; }, Element)) { if (Row.bElement) { return Row; } }
		return FRundeByggrad();
	};
	TestEqual(TEXT("Water"), Potency(EHordeElement::Water, 1.25f).Now, FString(TEXT("50%")));
	TestEqual(TEXT("Water har et tak"), Potency(EHordeElement::Water, 3.f).Now, FString(TEXT("65%")));
	TestEqual(TEXT("Time"), Potency(EHordeElement::Time, 2.f).Now, FString(TEXT("140%")));
	TestEqual(TEXT("Gravity"), Potency(EHordeElement::Gravity, 2.f).Now, FString(TEXT("30%")));
	TestEqual(TEXT("Ink"), Potency(EHordeElement::Ink, 1.5f).Now, FString(TEXT("30%")));
	TestEqual(TEXT("Magnetism"), Potency(EHordeElement::Magnetism, 2.f).Now, FString(TEXT("12")));
	TestEqual(TEXT("Smaa tall faar en desimal"), RundeBygg::PerSecond(25.0, 10.f), FString(TEXT("2.5")));
	TestEqual(TEXT("Store er hele"), RundeBygg::PerSecond(12344.0, 10.f), FString(TEXT("1,234")));
	TestEqual(TEXT("Foer runden er i gang"), RundeBygg::PerSecond(5.0, 0.f), FString(TEXT("0.0")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeSideTest, "Hordespill.Runde.SidenYourRun", RundeLoggTest::Flags)
bool FRundeSideTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	Flow.Confirm();
	Flow.StartRun();
	Flow.FinishEntering();
	Flow.ShowRun(true);
	TestFalse(TEXT("Finnes bare paa resultatet"), Flow.IsShowingRun());
	Flow.PlayerDied();
	TestFalse(TEXT("Tallene vises foerst"), Flow.IsShowingRun());
	Flow.Move(1);
	Flow.ShowRun(true);
	TestTrue(TEXT("Byttet beholder markeringen"), Flow.IsShowingRun() && Flow.GetMarked() == 1);
	Flow.Choose(EMenyvalg::Restart);
	Flow.PlayerDied();
	TestFalse(TEXT("Tallene foerst neste gang ogsaa"), Flow.IsShowingRun());
	return true;
}

#endif
