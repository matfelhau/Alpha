#include "../FigurRegler.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace FigurReglerTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFigurHandTest, "Hordespill.Figur.RiktigKasthaand", FigurReglerTest::Flags)
bool FFigurHandTest::RunTest(const FString&)
{
	TestTrue(TEXT("RightHand"), FigurRegler::IsRightHand(TEXT("RightHand")));
	TestTrue(TEXT("mixamorig:RightHand"), FigurRegler::IsRightHand(TEXT("mixamorig:RightHand")));
	TestFalse(TEXT("LeftHand"), FigurRegler::IsRightHand(TEXT("LeftHand")));
	TestFalse(TEXT("mixamorig:LeftHand"), FigurRegler::IsRightHand(TEXT("mixamorig:LeftHand")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFigurBlinkTest, "Hordespill.Figur.RiktigTreffblink", FigurReglerTest::Flags)
bool FFigurBlinkTest::RunTest(const FString&)
{
	TestTrue(TEXT("Alle materialene har Blink"), FigurRegler::BlinksWithMaterial({ true, true, true }));
	TestFalse(TEXT("Ingen har Blink"), FigurRegler::BlinksWithMaterial({ false, false }));
	TestFalse(TEXT("Foerste mangler Blink"), FigurRegler::BlinksWithMaterial({ false, true }));
	TestFalse(TEXT("Siste mangler Blink"), FigurRegler::BlinksWithMaterial({ true, false }));
	return true;
}

#endif
