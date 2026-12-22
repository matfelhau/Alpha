#include "../Meny/MenyFlyt.h"
#include "../Meny/MenyVersjoner.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace VersjonTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVersjonLesTest, "Hordespill.Versjoner.LeserLoggen", VersjonTest::Flags)
bool FVersjonLesTest::RunTest(const FString&)
{
	const TArray<FMenyVersjon> Versions = MenyVersjoner::Parse(TEXT("[{\"version\":\"v2\",\"date\":\"2026-12-22\",\"title\":\"Menus\",\"changes\":[\"One\",\"Two\"]},{\"title\":\"Uten versjon\"},7,{\"version\":\"v1\"}]"));
	if (!TestEqual(TEXT("Bare oppfoeringer med versjon"), Versions.Num(), 2)) { return false; }
	TestEqual(TEXT("Rekkefoelgen beholdes"), Versions[0].Version, FString(TEXT("v2")));
	TestEqual(TEXT("Dato"), Versions[0].Date, FString(TEXT("2026-12-22")));
	TestEqual(TEXT("Tittel"), Versions[0].Title, FString(TEXT("Menus")));
	TestTrue(TEXT("Nyheter"), Versions[0].Changes == TArray<FString>{ TEXT("One"), TEXT("Two") });
	TestEqual(TEXT("Felter kan mangle"), Versions[1].Changes.Num(), 0);
	TestEqual(TEXT("En tom fil stopper ikke spillet"), MenyVersjoner::Parse(FString()).Num(), 0);
	TestEqual(TEXT("En oedelagt fil stopper ikke spillet"), MenyVersjoner::Parse(TEXT("[{\"version\":")).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVersjonFilTest, "Hordespill.Versjoner.FilenErRiktig", VersjonTest::Flags)
bool FVersjonFilTest::RunTest(const FString&)
{
	const TArray<FMenyVersjon>& Versions = MenyVersjoner::All();
	if (!TestTrue(TEXT("Config/Versions.json kan leses"), Versions.Num() > 0)) { return false; }
	TestEqual(TEXT("Den oeverste er versjonen som spilles"), MenyVersjoner::GetCurrent(), Versions[0].Version);
	int32 Major = 0, Minor = 0;
	for (int32 Index = Versions.Num() - 1; Index >= 0; --Index)
	{
		const FMenyVersjon& Version = Versions[Index];
		TestTrue(TEXT("Alle feltene er fylt ut"), !Version.Date.IsEmpty() && !Version.Title.IsEmpty() && Version.Changes.Num() > 0);
		// Nedenfra og opp er neste enten et nytt helt tall eller en liten retting: v1, v2, v2.1, v3.
		if (Version.Version == FString::Printf(TEXT("v%d.%d"), Major, Minor + 1)) { ++Minor; continue; }
		Minor = 0;
		TestEqual(TEXT("Ingen versjoner er hoppet over"), Version.Version, FString::Printf(TEXT("v%d"), ++Major));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVersjonSideTest, "Hordespill.Versjoner.SidenIMenyen", VersjonTest::Flags)
bool FVersjonSideTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	Flow.Confirm();
	Flow.Choose(EMenyvalg::Updates);
	TestTrue(TEXT("Updates aapnes fra hovedmenyen"), Flow.GetSide() == EMenyside::Updates);
	TestTrue(TEXT("Runden er ikke i gang"), Flow.IsBeforeRun() && !Flow.IsHoldingRun());
	TestTrue(TEXT("Enter gjoer ingenting"), Flow.Confirm() == EMenyhandling::None && Flow.GetSide() == EMenyside::Updates);
	Flow.Back();
	TestTrue(TEXT("Tilbake med Updates markert"), Flow.GetSide() == EMenyside::Main && FMenyFlyt::GetChoices(EMenyside::Main)[Flow.GetMarked()] == EMenyvalg::Updates);
	return true;
}

#endif
