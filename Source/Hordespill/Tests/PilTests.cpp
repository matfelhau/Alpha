#include "../Meny/RundePil.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundePilTest, "Hordespill.Runde.PilerMotMaalet", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRundePilTest::RunTest(const FString&)
{
	TestTrue(TEXT("Midt paa skjermen trengs ingen pil"), RundePil::IsSeen(FVector2f(0.5f, 0.5f)));
	TestFalse(TEXT("Utenfor til hoeyre"), RundePil::IsSeen(FVector2f(1.2f, 0.5f)));
	TestFalse(TEXT("Saa vidt innenfor teller ikke"), RundePil::IsSeen(FVector2f(0.5f, 0.99f)));

	constexpr float W = 1920.f;
	constexpr float H = 1080.f;
	const FVector2f Middle(960.f, 500.f);
	for (int32 Step = 0; Step < 32; ++Step)
	{
		const float Angle = UE_TWO_PI * Step / 32.f;
		const FVector2f Direction(FMath::Cos(Angle), FMath::Sin(Angle));
		const FVector2f Place = RundePil::GetPlace(Middle, Direction, W, H);
		TestTrue(TEXT("Klar av kantene og det som staar der"), Place.X >= 149.f && Place.X <= W - 149.f && Place.Y >= 229.f && Place.Y <= H - 299.f);
		const FVector2f Way = (Place - Middle).GetSafeNormal();
		TestTrue(TEXT("I retning av maalet"), FVector2f::DotProduct(Way, Direction) > 0.999f);
	}
	const FVector2f Outside = RundePil::GetPlace(FVector2f(1900.f, 1070.f), FVector2f(1.f, 0.f), W, H);
	TestTrue(TEXT("Spilleren i hjoernet"), Outside.X <= W - 149.f && Outside.Y <= H - 299.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRundePilPlassTest, "Hordespill.Runde.PilerDekkerIkkeHverandre", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FRundePilPlassTest::RunTest(const FString&)
{
	const FVector2f Right(1.f, 0.f);
	const TArray<FVector2f> Boss = { FVector2f(1700.f, 500.f) };
	TestTrue(TEXT("Alene blir den staaende"), RundePil::Separate(Boss[0], Right, {}).Equals(Boss[0]));
	const FVector2f Chest = RundePil::Separate(FVector2f(1700.f, 540.f), Right, Boss);
	TestTrue(TEXT("Samme vei: den andre flytter innover"), Chest.X < Boss[0].X && FVector2f::Distance(Chest, Boss[0]) > 150.f);
	const FVector2f Far(200.f, 500.f);
	TestTrue(TEXT("Hver sin vei: ingen flytter"), RundePil::Separate(Far, Right * -1.f, Boss).Equals(Far));
	return true;
}

#endif
