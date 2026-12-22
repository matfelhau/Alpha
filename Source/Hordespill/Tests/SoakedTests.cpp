#include "../SoakedRules.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SoakedTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoakedSpeedTest, "Hordespill.Soaked.BremserMenHolderAldriFast", SoakedTest::Flags)
bool FSoakedSpeedTest::RunTest(const FString& Parameters)
{
	using namespace SoakedRules;
	TestEqual(TEXT("Toerr fiende gaar som foer"), GetSpeedFactor(0.f, 1.f, 1.f), 1.f);
	TestEqual(TEXT("Vaat fiende er tregere"), GetSpeedFactor(Time, 1.f, 1.f), 1.f - Slow);
	TestTrue(TEXT("Sterkere effekt bremser mer"), GetSpeedFactor(Time, 1.5f, 1.f) < GetSpeedFactor(Time, 1.f, 1.f));
	TestEqual(TEXT("Taket holder"), GetSpeedFactor(Time, 100.f, 1.f), 1.f - MaxSlow);
	TestTrue(TEXT("Store bremses mindre"), GetSpeedFactor(Time, 1.f, 0.3f) > GetSpeedFactor(Time, 1.f, 1.f));
	TestEqual(TEXT("Den som taaler alt, bremses ikke"), GetSpeedFactor(Time, 1.f, 0.f), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoakedDryTest, "Hordespill.Soaked.ToerkerUtenHopp", SoakedTest::Flags)
bool FSoakedDryTest::RunTest(const FString& Parameters)
{
	using namespace SoakedRules;
	float Before = GetSpeedFactor(Time, 1.f, 1.f);
	float Biggest = 0.f;
	bool bRises = true;
	for (int32 Step = 1; Step <= 240; ++Step)
	{
		const float Now = GetSpeedFactor(Time - Step / 60.f, 1.f, 1.f);
		bRises &= Now >= Before;
		Biggest = FMath::Max(Biggest, Now - Before);
		Before = Now;
	}
	TestTrue(TEXT("Farten kommer bare tilbake"), bRises);
	TestTrue(TEXT("Uten hopp"), Biggest < 0.02f);
	TestTrue(TEXT("Helt tilbake til slutt"), FMath::Abs(Before - 1.f) < 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoakedPushTest, "Hordespill.Soaked.ForsteTreffGirIkkeEkstraDytt", SoakedTest::Flags)
bool FSoakedPushTest::RunTest(const FString& Parameters)
{
	using namespace SoakedRules;
	TestEqual(TEXT("Toerr foer treffet"), GetPushFactor(0.f, 1.f), 1.f);
	TestEqual(TEXT("Vaat foer treffet"), GetPushFactor(1.f, 1.f), 1.f + ExtraPush);
	TestEqual(TEXT("Taket holder"), GetPushFactor(1.f, 100.f), 1.f + MaxExtraPush);
	return true;
}

#endif
