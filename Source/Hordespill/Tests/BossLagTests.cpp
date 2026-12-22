#include "../Meny/HudLag.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossLagMeldtTest, "Hordespill.BossLag.LageneErMeldtInn", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FBossLagMeldtTest::RunTest(const FString&)
{
	auto Find = [](const TCHAR* Id) { return TMeldt<FRundeLag>::All().FindByPredicate([Id](const FRundeLag& Part) { return Part.Id == FName(Id); }); };
	const FRundeLag* Moment = Find(TEXT("boss-moment"));
	if (!TestNotNull(TEXT("Ankomsten er meldt inn"), Moment)) { return false; }
	TestFalse(TEXT("Ankomsten ligger over maalerne"), Moment->bUnder);
	for (const TCHAR* Id : { TEXT("tough"), TEXT("boss-effects"), TEXT("boss-break"), TEXT("boss-second"), TEXT("danger"), TEXT("stages"), TEXT("chest-odds"), TEXT("new-enemy") })
	{
		const FRundeLag* Part = Find(Id);
		if (!TestNotNull(Id, Part)) { continue; }
		TestTrue(TEXT("Laget kan lages"), static_cast<bool>(Part->Make));
		TestTrue(TEXT("Ankomsten dekker laget"), Part->bUnder || Part->Order < Moment->Order);
	}
	const FRundeLag* Tough = Find(TEXT("tough"));
	TestTrue(TEXT("Livet over fiender ligger under maalerne"), Tough && Tough->bUnder);
	return true;
}

#endif
