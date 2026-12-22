#include "../ElementEffects.h"
#include "../HordeRoster.h"
#include "../Meny/Lagharmoni.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLagharmoniTest, "Hordespill.Lag.HarmoniViserBareDetSomVirker", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FLagharmoniTest::RunTest(const FString&)
{
	const FLagmedlem Aurora{ TEXT("aurora"), EHordeElement::Fire, { TEXT("RadiantArc"), TEXT("Trail"), TEXT("Burst") }, FName() };
	const FLagmedlem Lyric{ TEXT("lyric"), EHordeElement::Sound, { TEXT("PowerChord"), TEXT("Drop"), TEXT("Encore") }, TEXT("Encore") };
	const FLagmedlem Juniper{ TEXT("juniper"), EHordeElement::Bloom, { TEXT("Reap"), TEXT("Overgrowth"), TEXT("Harvest") }, TEXT("Overgrowth") };
	const FLagmedlem Tamsin{ TEXT("tamsin"), EHordeElement::Fire, { TEXT("FlareKick"), TEXT("WildfireDash"), TEXT("Flashpoint") }, TEXT("Flashpoint") };
	const FLagmedlem Maya{ TEXT("clementine"), EHordeElement::Bloom, { TEXT("PetalRing"), TEXT("SafeGarden"), TEXT("GoldenHour") }, TEXT("SafeGarden") };

	const TArray<FLagbaand> Garden = Lagharmoni::Find({ Aurora, Lyric, Juniper });
	TestTrue(TEXT("Fire og Bloom"), Garden.Num() == 1 && Garden[0].First == 0 && Garden[0].Second == 2 && Garden[0].Title == TEXT("Wildfire"));
	const TArray<FLagbaand> Whole = Lagharmoni::Find({ Aurora, Tamsin, Maya });
	TestTrue(TEXT("Alle tre henger sammen"), Whole.Num() == 3 && Whole[0].Title == TEXT("Shared Flames") && Whole[2].First == 1 && Whole[2].Second == 2);
	TestEqual(TEXT("Hjelpere bruker bare den ene evnen sin"), Lagharmoni::Find({ Lyric, Juniper, Maya }).Num(), 0);
	FLagmedlem Played = Juniper;
	Played.Assist = FName();
	TestTrue(TEXT("Spilt selv faar Harvest flere blomster"), Lagharmoni::Find({ Played, Maya }).Num() == 1);
	TestEqual(TEXT("Alene"), Lagharmoni::Find({ Aurora }).Num(), 0);
	return true;
}

#endif
