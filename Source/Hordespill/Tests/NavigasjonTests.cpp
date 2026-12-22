#include "../Meny/MenyNavigasjon.h"
#include "Engine/UserInterfaceSettings.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNavigasjonTest, "Hordespill.Meny.TabFlytterIkkeTastaturet", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FNavigasjonTest::RunTest(const FString&)
{
	const FMenyNavigasjon Navigation;
	for (const FKey& Key : { EKeys::Tab, EKeys::Up, EKeys::Right, EKeys::Gamepad_DPad_Down })
	{
		const FKeyEvent Event(Key, FModifierKeysState(), 0, false, 0, 0);
		TestTrue(Key.ToString() + TEXT(" flytter ikke tastaturet"), Navigation.GetNavigationDirectionFromKey(Event) == EUINavigation::Invalid);
	}
	TestTrue(TEXT("Unreal tegner aldri sin egen ramme"), GetDefault<UUserInterfaceSettings>()->RenderFocusRule == ERenderFocusRule::Never);
	return true;
}

#endif
