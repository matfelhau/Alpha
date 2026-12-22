#include "../FireballSim.h"
#include "../PickupSim.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace SimBoundaryTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballDirectionBoundaryTest, "Hordespill.Grenser.IldkuleKreverRetning", SimBoundaryTest::Flags)
bool FFireballDirectionBoundaryTest::RunTest(const FString&)
{
	FFireballSim Sim;
	const FVector Here = FVector::ZeroVector;
	TestFalse(TEXT("Uten retning"), Sim.Fire(Here, FVector::ZeroVector, Here));
	TestFalse(TEXT("Bare hoeyde gir ingen retning langs bakken"), Sim.Fire(Here, FVector::UpVector, Here));
	TestEqual(TEXT("Avviste skudd tar ingen plass"), Sim.GetActiveBallCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFireballPoolBoundaryTest, "Hordespill.Grenser.FullKuleliste", SimBoundaryTest::Flags)
bool FFireballPoolBoundaryTest::RunTest(const FString&)
{
	FFireballSim Sim;
	const FVector Here = FVector::ZeroVector;
	for (int32 I = 0; I < FFireballSim::MaxBalls; ++I)
	{
		if (!TestTrue(TEXT("Ledig plass kan brukes"), Sim.Fire(Here, FVector::ForwardVector, Here))) { return false; }
	}
	TestFalse(TEXT("Full liste avviser neste skudd"), Sim.Fire(Here, FVector::RightVector, Here));
	int32 Checked = 0;
	Sim.Step(0.001f, [&Checked, this](const FVector& Start, const FVector& End)
	{
		TestTrue(TEXT("Ingen av de gamle skuddene er erstattet"), End.X > Start.X && End.Y == Start.Y);
		FFireballHit Hit;
		Hit.bHit = ++Checked == 1;
		Hit.Location = End;
		return Hit;
	});
	TestEqual(TEXT("Alle ble sjekket"), Checked, FFireballSim::MaxBalls);
	TestTrue(TEXT("Ett treff gir en ledig plass"), Sim.Fire(Here, FVector::RightVector, Here));
	TestFalse(TEXT("Bare en plass ble ledig"), Sim.Fire(Here, FVector::RightVector, Here));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPickupStopBoundaryTest, "Hordespill.Grenser.DoedAvbryterExpTrekk", SimBoundaryTest::Flags)
bool FPickupStopBoundaryTest::RunTest(const FString&)
{
	FPickupSim Sim;
	TArray<FPickup> Collected;
	const FVector2f Origin(0.f, 0.f);
	Sim.Drop(EPickupType::Exp, Origin, 0);
	Sim.Drop(EPickupType::Exp, Origin, -1);
	TestEqual(TEXT("Ikke-positive verdier lager ingen biter"), Sim.Num(), 0);

	Sim.Drop(EPickupType::Exp, Origin, 7);
	Sim.Step(FPickupSim::HopTime * 0.5f, Origin, true, Collected);
	TestTrue(TEXT("Kan ikke plukkes opp i hoppet"), Collected.IsEmpty());
	Sim.Step(FPickupSim::HopTime, Origin, false, Collected);
	if (!TestEqual(TEXT("En bit landet"), Sim.Num(), 1)) { return false; }

	const FPickupRules& Rules = FPickupSim::GetRules(EPickupType::Exp);
	const FVector2f Player = Sim.GetItems()[0].Position + FVector2f((Rules.CollectRadius + Rules.AttractRadius) * 0.5f, 0.f);
	Sim.Step(0.001f, Player, true, Collected);
	if (!TestEqual(TEXT("Fortsatt paa vei"), Sim.Num(), 1)) { return false; }
	const FVector2f Before = Sim.GetItems()[0].Position;
	TestTrue(TEXT("Trekk har startet"), Sim.GetItems()[0].PullTime >= 0.f);
	Sim.Step(1.f, Player, false, Collected);
	TestTrue(TEXT("Ingen EXP etter doed"), Collected.IsEmpty());
	if (!TestEqual(TEXT("Biten er fortsatt der"), Sim.Num(), 1)) { return false; }
	TestTrue(TEXT("Staar stille"), Sim.GetItems()[0].Position == Before);
	TestTrue(TEXT("Trekket er avbrutt"), Sim.GetItems()[0].PullTime < 0.f);
	Sim.Reset();
	Sim.Step(1.f, Before, true, Collected);
	TestTrue(TEXT("Ingen gammel EXP i ny runde"), Collected.IsEmpty() && Sim.Num() == 0);
	return true;
}
#endif
