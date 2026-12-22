#include "../Meny/RundeTreff.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace TreffTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FRundeTreff Make(float Time, float Before, float After, EHordeKind Kind = EHordeKind::Gloamling)
	{
		FRundeTreff Hit;
		Hit.Time = Time;
		Hit.Before = Before;
		Hit.After = After;
		Hit.Kind = Kind;
		return Hit;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTreffDoedTest, "Hordespill.Runde.HvaSomDrepte", TreffTest::Flags)
bool FTreffDoedTest::RunTest(const FString&)
{
	using namespace TreffTest;
	FRundeTreffLogg Log;
	TestEqual(TEXT("Ingen treff"), Log.GetDeath().Hits.Num(), 0);
	TestTrue(TEXT("Og ingen tekst"), Log.GetDeath().GetName().IsEmpty() && Log.GetDeath().GetSummary().IsEmpty());
	Log.Add(Make(10.f, 100.f, 90.f));
	Log.Add(Make(50.f, 64.f, 48.f));
	TestEqual(TEXT("Hun lever ennaa"), Log.GetDeath().Hits.Num(), 0);
	Log.Add(Make(51.f, 48.f, 36.f, EHordeKind::Lancer));
	Log.Add(Make(53.f, 22.f, 0.f));
	Log.SetSurrounded(true);
	FRundeDoed Death = Log.GetDeath();
	if (!TestEqual(TEXT("Det gamle treffet er ikke med"), Death.Hits.Num(), 3)) { return false; }
	TestEqual(TEXT("Den som traff sist, i flertall"), Death.GetName(), FString(TEXT("Gloamlings")));
	TestEqual(TEXT("Antall og tid"), Death.GetSummary(), FString(TEXT("3 hits in 3 seconds.")));
	TestEqual(TEXT("Omringet"), Death.GetReason(), FString(TEXT("You were surrounded.")));
	TestEqual(TEXT("Tapet i hele tall"), Death.Hits[0].GetDamage(), 16);

	Log.Reset();
	Log.Add(Make(5.f, 20.f, 0.f, EHordeKind::Bellwether));
	Death = Log.GetDeath();
	TestTrue(TEXT("En boss i ett treff"), Death.GetName() == TEXT("The Bellwether") && Death.GetSummary() == TEXT("One hit."));
	TestTrue(TEXT("Reset glemmer at hun var omringet"), Death.GetReason().IsEmpty());

	Log.Reset();
	for (int32 Hit = 0; Hit < 9; ++Hit) { Log.Add(Make(0.5f * Hit, 90.f - 10.f * Hit, 80.f - 10.f * Hit, EHordeKind::Bellwether)); }
	Death = Log.GetDeath();
	TestEqual(TEXT("Bare de siste"), Death.Hits.Num(), FRundeTreffLogg::MaxHits);
	TestEqual(TEXT("Bosser faar aldri flertall"), Death.GetName(), FString(TEXT("The Bellwether")));
	FRundeTreff Shot = Make(5.f, 5.f, 0.f, EHordeKind::Count);
	Shot.bShot = true;
	Log.Add(Shot);
	TestEqual(TEXT("Skutt"), Log.GetDeath().GetReason(), FString(TEXT("Shot from a distance.")));
	TestTrue(TEXT("Ukjent har ikke navn"), Log.GetDeath().GetName().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTreffOmringetTest, "Hordespill.Runde.Omringet", TreffTest::Flags)
bool FTreffOmringetTest::RunTest(const FString&)
{
	TArray<FVector2f> Offsets;
	for (int32 Index = 0; Index < 8; ++Index) { Offsets.Add(FVector2f(100.f + Index, 50.f)); }
	TestFalse(TEXT("Alle paa samme kant"), FRundeTreffLogg::IsSurrounded(Offsets));
	Offsets.Add(FVector2f(-100.f, 50.f));
	Offsets.Add(FVector2f(-1000.f, -50.f));
	TestFalse(TEXT("Den tredje kanten er for langt unna"), FRundeTreffLogg::IsSurrounded(Offsets));
	Offsets.Add(FVector2f(-100.f, -50.f));
	TestTrue(TEXT("Tre kanter"), FRundeTreffLogg::IsSurrounded(Offsets));
	const TArray<FVector2f> Few = { FVector2f(90.f, 90.f), FVector2f(-90.f, 90.f), FVector2f(90.f, -90.f), FVector2f(-90.f, -90.f) };
	TestFalse(TEXT("Fire er for faa"), FRundeTreffLogg::IsSurrounded(Few));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTreffFareTest, "Hordespill.Runde.VarselOmLiteLiv", TreffTest::Flags)
bool FTreffFareTest::RunTest(const FString&)
{
	TestEqual(TEXT("Ingen fare paa grensen"), RundeFare::GetDanger(25.f, 100.f), 0.f);
	TestTrue(TEXT("Fare rett under"), RundeFare::GetDanger(24.9f, 100.f) > 0.f);
	TestTrue(TEXT("Mer fare med mindre liv"), RundeFare::GetDanger(5.f, 100.f) > RundeFare::GetDanger(20.f, 100.f));
	TestTrue(TEXT("Grensen foelger det hoeyeste livet"), RundeFare::GetDanger(30.f, 140.f) > 0.f);
	TestEqual(TEXT("Ikke etter doeden"), RundeFare::GetDanger(0.f, 100.f), 0.f);
	TestEqual(TEXT("Merket er helt rett etter treffet"), RundeFare::GetMark(0.1f), 1.f);
	TestEqual(TEXT("Og borte til slutt"), RundeFare::GetMark(RundeFare::MarkSeconds), 0.f);
	TestEqual(TEXT("Mot hoeyre"), RundeFare::GetAngle(FVector2f(100.f, 0.f)), 0.f, 0.001f);
	const float Angle = RundeFare::GetAngle(FVector2f(60.f, 80.f));
	const FVector2f Place(FMath::Cos(Angle), FMath::Sin(Angle) * RundeFare::Flat);
	TestEqual(TEXT("Buen ligger i samme retning selv om den er flat"), Place.Y / Place.X, 80.f / 60.f, 0.001f);
	return true;
}

#endif
