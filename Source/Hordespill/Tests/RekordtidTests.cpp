#include "../Meny/Rekordtid.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace RekordtidTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Hvor mange ganger beskjeden kommer fram mellom to tidspunkt. */
	int32 CountShown(FRekordvarsel& Notice, float From, float To, float Best, float Step)
	{
		int32 Count = 0;
		for (float Time = From; Time < To; Time += Step)
		{
			const bool bBefore = Notice.GetShown() > 0.f;
			Notice.Update(Time, Best, Step, false);
			Count += !bBefore && Notice.GetShown() > 0.f ? 1 : 0;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRekordAvstandTest, "Hordespill.Rekordtid.Avstand", RekordtidTest::Flags)
bool FRekordAvstandTest::RunTest(const FString&)
{
	TestEqual(TEXT("Hele sekunder igjen"), Rekordtid::GetMissing(252.9f, 348.2f), 96);
	TestEqual(TEXT("Aldri under null"), Rekordtid::GetMissing(400.f, 348.f), 0);
	TestFalse(TEXT("Uten rekord er ingenting slaatt"), Rekordtid::IsBeaten(500.f, 0.f));
	TestFalse(TEXT("Samme tid paa klokken er ikke ny rekord"), Rekordtid::IsBeaten(348.9f, 348.1f));
	TestTrue(TEXT("Neste sekund er det"), Rekordtid::IsBeaten(349.f, 348.9f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRekordLinjeTest, "Hordespill.Rekordtid.Linjen", RekordtidTest::Flags)
bool FRekordLinjeTest::RunTest(const FString&)
{
	const TArray<FRundeBosskamp> Fights = { { TEXT("Ram"), 180.f, 220.f, true }, { TEXT("Moth"), 240.f, 252.f, false } };
	const Rekordtid::FLinje Behind = Rekordtid::MakeLine(252.f, 336.f, Fights);
	TestEqual(TEXT("Rekorden er enden av linja"), Behind.Best, 1.f);
	TestEqual(TEXT("Runden stopper foer"), Behind.Run, 0.75f, 0.001f);
	if (!TestEqual(TEXT("Begge bossene"), Behind.Bosses.Num(), 2)) { return false; }
	TestTrue(TEXT("Bossene staar der de kom, i runden"), Behind.Bosses[0].At < Behind.Bosses[1].At && Behind.Bosses[1].At < Behind.Run);
	TestTrue(TEXT("Bare den foerste ble slaatt"), Behind.Bosses[0].bDefeated && !Behind.Bosses[1].bDefeated);

	const Rekordtid::FLinje Ahead = Rekordtid::MakeLine(400.f, 100.f, {});
	TestEqual(TEXT("Ny rekord: runden er enden"), Ahead.Run, 1.f);
	TestEqual(TEXT("Den gamle staar inne paa linja"), Ahead.Best, 0.25f, 0.001f);
	const Rekordtid::FLinje Empty = Rekordtid::MakeLine(0.f, 0.f, {});
	TestTrue(TEXT("Tom runde deler ikke paa null"), Empty.Run == 0.f && Empty.Best == 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRekordvarselTest, "Hordespill.Rekordtid.VarselEnGang", RekordtidTest::Flags)
bool FRekordvarselTest::RunTest(const FString&)
{
	using namespace RekordtidTest;
	for (const float Step : { 1.f / 30.f, 1.f / 144.f })
	{
		FRekordvarsel Notice;
		TestEqual(TEXT("Ikke foer rekorden"), CountShown(Notice, 0.f, 20.9f, 20.5f, Step), 0);
		TestEqual(TEXT("En gang etter"), CountShown(Notice, 20.9f, 60.f, 20.5f, Step), 1);
		TestEqual(TEXT("Viser den som ble slaatt"), Notice.GetBeaten(), 20.5f);
		TestEqual(TEXT("Borte etterpaa"), Notice.GetShown(), 0.f);
		TestEqual(TEXT("Paa nytt i neste runde"), CountShown(Notice, 0.f, 80.f, 60.f, Step), 1);
	}
	FRekordvarsel First;
	TestEqual(TEXT("Foerste runde har ingen rekord"), CountShown(First, 0.f, 100.f, 0.f, 0.1f), 0);
	FRekordvarsel Late;
	TestEqual(TEXT("Kommer vi inn etter at den er slaatt, er det ikke noe nytt"), CountShown(Late, 50.f, 80.f, 20.f, 0.1f), 0);

	// Et varsel om en boss gaar foran, og beskjeden kommer etterpaa.
	FRekordvarsel Waiting;
	Waiting.Update(20.f, 20.f, 0.1f, true);
	Waiting.Update(21.f, 20.f, 0.1f, true);
	Waiting.Update(24.f, 20.f, 3.f, true);
	TestEqual(TEXT("Venter"), Waiting.GetShown(), 0.f);
	Waiting.Update(24.3f, 20.f, 0.3f, false);
	TestEqual(TEXT("Kommer naar plassen er ledig"), Waiting.GetShown(), 1.f);
	return true;
}

#endif
