#include "../Meny/Lag/RundeLagLagring.h"
#include "../Meny/RundeRo.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace RundeRoTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr float Frame = 1.f / 60.f;

	void Wait(FRundeHeling& Healing, float Health, float Seconds)
	{
		for (float Time = 0.f; Time < Seconds; Time += Frame) { Healing.Update(Health, 100.f, Frame); }
	}

	void Wait(FRundeRo& Quiet, bool bFight, bool bWanted, float Seconds)
	{
		for (float Time = 0.f; Time < Seconds; Time += Frame) { Quiet.Update(bFight, bWanted, Frame); }
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeHelingTest, "Hordespill.Runde.HelingIGroent", RundeRoTest::Flags)
bool FRundeHelingTest::RunTest(const FString&)
{
	using namespace RundeRoTest;
	FRundeHeling Healing;
	Wait(Healing, 45.f, 0.1f);
	TestTrue(TEXT("Livet hun starter med, er ikke heling"), Healing.GetSettled() == 45.f && Healing.GetShown() == 0.f);
	Healing.Update(63.f, 100.f, Frame);
	TestTrue(TEXT("Tallet kommer med en gang"), Healing.GetAmount() == 18 && Healing.GetShown() == 1.f);
	TestEqual(TEXT("Den groenne delen er hele paafyllet"), Healing.GetSettled(), 45.f);
	Wait(Healing, 63.f, 0.6f);
	TestTrue(TEXT("Den fylles sakte"), Healing.GetSettled() > 45.f && Healing.GetSettled() < 63.f);
	Healing.Update(70.f, 100.f, Frame);
	TestEqual(TEXT("To paa rad slaas sammen"), Healing.GetAmount(), 25);
	const float Before = Healing.GetSettled();
	Healing.Update(60.f, 100.f, Frame);
	TestEqual(TEXT("Et treff tar det groenne foerst"), Healing.GetSettled(), Before);
	Healing.Update(20.f, 100.f, Frame);
	TestEqual(TEXT("Aldri over livet hun har"), Healing.GetSettled(), 20.f);
	Wait(Healing, 20.f, 2.f);
	TestEqual(TEXT("Tallet er borte"), Healing.GetShown(), 0.f);
	Healing.Update(20.3f, 100.f, Frame);
	TestEqual(TEXT("Under et helt liv viser ikke +0"), Healing.GetShown(), 0.f);
	Healing.Update(25.3f, 100.f, Frame);
	TestEqual(TEXT("Det forrige tallet er glemt"), Healing.GetAmount(), 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeRoTest, "Hordespill.Runde.RoligSkjerm", RundeRoTest::Flags)
bool FRundeRoTest::RunTest(const FString&)
{
	using namespace RundeRoTest;
	FRundeRo Quiet;
	TestEqual(TEXT("Synlig fra start"), Quiet.GetShown(), 1.f);
	Wait(Quiet, false, true, FRundeRo::Wait - 0.1f);
	TestEqual(TEXT("Et lite opphold er ikke ro"), Quiet.GetShown(), 1.f);
	Wait(Quiet, false, true, 0.1f + 0.5f * FRundeRo::OutSeconds);
	TestTrue(TEXT("Toner ut"), Quiet.GetShown() > 0.f && Quiet.GetShown() < 1.f);
	Wait(Quiet, false, true, FRundeRo::OutSeconds);
	TestEqual(TEXT("Helt borte"), Quiet.GetShown(), 0.f);
	Wait(Quiet, true, true, FRundeRo::InSeconds + 0.05f);
	TestEqual(TEXT("Kampen henter alt fram"), Quiet.GetShown(), 1.f);
	Wait(Quiet, false, true, 10.f);
	Wait(Quiet, false, false, FRundeRo::InSeconds + 0.05f);
	TestEqual(TEXT("Slaatt av i Settings"), Quiet.GetShown(), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundeExpTest, "Hordespill.Runde.ExpLyserNaerNivaa", RundeRoTest::Flags)
bool FRundeExpTest::RunTest(const FString&)
{
	TestEqual(TEXT("Moerk i starten"), RundeExp::GetNear(0.5f), 0.f);
	TestEqual(TEXT("Halvveis"), RundeExp::GetNear(0.5f * (1.f + RundeExp::NearFrom)), 0.5f, 0.001f);
	TestEqual(TEXT("Full"), RundeExp::GetNear(1.f), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundedelValgTest, "Hordespill.Runde.DeleneKanSlaasAv", RundeRoTest::Flags)
bool FRundedelValgTest::RunTest(const FString&)
{
	// Et eget objekt, saa valgene til spilleren ikke roeres.
	URundeLagLagring* Choices = NewObject<URundeLagLagring>();
	for (int32 Index = 0; Index < URundeLagLagring::Num; ++Index)
	{
		const ERundedel Part = static_cast<ERundedel>(Index);
		TestTrue(TEXT("Har et navn"), FCString::Strlen(URundeLagLagring::GetName(Part)) > 0);
		Choices->Set(Part, false);
		TestFalse(TEXT("Av"), Choices->IsOn(Part));
		Choices->Set(Part, true);
		TestTrue(TEXT("Paa igjen"), Choices->IsOn(Part));
	}
	return true;
}

#endif
