#include "FigurHvile.h"
#include "HordeRoster.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace FigurHvileTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr double IdleLength = 6.0;
	constexpr float Step = 1.f / 60.f;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHvileRekkefolgeTest, "Hordespill.Figurhvile.KlippeneBytterPaa", FigurHvileTest::Flags)
bool FHvileRekkefolgeTest::RunTest(const FString&)
{
	using namespace FigurHvileTest;
	const TArray<double> Clips = { 4.5, 5.0 };
	FFigurHvile Rest;
	TArray<int32> Order;
	bool bAlwaysInside = true;
	for (int32 Frame = 0; Frame < 60 * 30; ++Frame)
	{
		Rest.Step(Step, true, IdleLength, Clips);
		if (Order.Num() == 0 || Order.Last() != Rest.GetClip()) { Order.Add(Rest.GetClip()); }
		bAlwaysInside &= Rest.GetTime() >= 0.0 && Rest.GetTime() < (Rest.GetClip() == FFigurHvile::Idle ? IdleLength : Clips[Rest.GetClip()]);
	}
	TestTrue(TEXT("Hilser foerst, og har en runde Idle mellom klippene"), Order == TArray<int32>{ 0, FFigurHvile::Idle, 1, FFigurHvile::Idle, 0, FFigurHvile::Idle });
	TestTrue(TEXT("Tiden er alltid inne i klippet"), bAlwaysInside);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHvileOvergangTest, "Hordespill.Figurhvile.MyktBytteMidtI", FigurHvileTest::Flags)
bool FHvileOvergangTest::RunTest(const FString&)
{
	using namespace FigurHvileTest;
	const TArray<double> Clips = { 4.5, 5.0 };
	FFigurHvile Rest;
	for (int32 Frame = 0; Frame < 120; ++Frame) { Rest.Step(Step, false, IdleLength, Clips); }
	TestEqual(TEXT("Bare Idle i runden"), Rest.GetClip(), FFigurHvile::Idle);
	Rest.Step(Step, true, IdleLength, Clips);
	TestEqual(TEXT("Klippet starter med en gang"), Rest.GetClip(), 0);
	TestTrue(TEXT("Idle tones ut derfra den var"), Rest.GetOldClip() == FFigurHvile::Idle && Rest.GetOldTime() > 1.9 && Rest.GetOldWeight() > 0.9f);
	for (int32 Frame = 0; Frame < 30; ++Frame) { Rest.Step(Step, true, IdleLength, Clips); }
	TestEqual(TEXT("Overgangen er ferdig"), Rest.GetOldWeight(), 0.f);
	Rest.Step(Step, false, IdleLength, Clips);
	TestTrue(TEXT("Avbrytes mykt naar runden starter"), Rest.GetClip() == FFigurHvile::Idle && Rest.GetOldClip() == 0 && Rest.GetOldWeight() > 0.9f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHvileUtenKlippTest, "Hordespill.Figurhvile.UtenKlipp", FigurHvileTest::Flags)
bool FHvileUtenKlippTest::RunTest(const FString&)
{
	using namespace FigurHvileTest;
	FFigurHvile Rest;
	for (int32 Frame = 0; Frame < 600; ++Frame) { Rest.Step(Step, true, IdleLength, {}); }
	TestTrue(TEXT("Idle gaar i loekke"), Rest.GetClip() == FFigurHvile::Idle && Rest.GetTime() > 3.5 && Rest.GetTime() < 4.5);
	Rest.Step(Step, true, 0.0, {});
	TestEqual(TEXT("Uten Idle staar tiden stille"), Rest.GetTime(), 0.0);

	const UHordeRoster& Roster = UHordeRoster::Get();
	for (const FHordeCharacter& Character : Roster.GetCharacters())
	{
		if (Character.bUndecided) { continue; }
		TestEqual(Character.Id.ToString() + TEXT(" har to egne klipp"), Roster.GetIdleActs(Character).Num(), 2);
	}
	return true;
}

#endif
