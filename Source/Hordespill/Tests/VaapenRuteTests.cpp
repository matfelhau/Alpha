#include "../Meny/VaapenRute.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace VaapenRuteTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVaapenRuteTest, "Hordespill.Meny.RutenBakVaapenet", VaapenRuteTest::Flags)
bool FVaapenRuteTest::RunTest(const FString&)
{
	ElementRom::FFlate Plate;
	const FLinearColor Pink(1.f, 0.1f, 0.45f);
	VaapenRute::Build(Plate, Pink);
	const int32 Count = Plate.Places.Num();
	VaapenRute::Build(Plate, Pink);
	TestTrue(TEXT("Bygges paa nytt, ikke oppaa"), Count > 0 && Plate.Places.Num() == Count && Plate.Colors.Num() == Count && Plate.Triangles.Num() % 3 == 0);
	bool bInside = true;
	bool bSolid = true;
	double Widest = 0.0;
	for (const FVector& Place : Plate.Places)
	{
		Widest = FMath::Max(Widest, FMath::Abs(Place.Y));
		// Aldri fram til vaapenet.
		bInside &= Place.X <= 0.0 && Place.X > -5.0;
	}
	for (const int32 Corner : Plate.Triangles) { bInside &= Corner >= 0 && Corner < Count; }
	for (const FLinearColor& Color : Plate.Colors) { bSolid &= Color.A == 1.f; }
	TestTrue(TEXT("Alt ligger bak vaapenet"), bInside);
	TestTrue(TEXT("Ingen farge er gjennomsiktig"), bSolid);
	// Ved kameraet paa Characters (840 cm unna, 40 grader) er aapningen mellom listen og fanene 660 piksler av 1920.
	const double Pixels = 2.0 * Widest * 960.0 / ((840.0 + VaapenRute::Behind) * FMath::Tan(FMath::DegreesToRadians(20.0)));
	TestTrue(TEXT("Faar plass mellom listen og fanene"), Pixels > 540.0 && Pixels < 620.0);
	return true;
}

#endif
