#include "../Meny/HurtigValg.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHurtigValgTest, "Hordespill.Meny.HurtigValg", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FHurtigValgTest::RunTest(const FString&)
{
	FHurtigValg Choice;
	FMenyInnstillinger Settings;
	Settings.DamageNumbers = EMenyskadetall::Big;
	Choice.Move(1);
	Choice.Change(Settings, -1);
	TestTrue(TEXT("Utenfor panelet skjer ingenting"), !Choice.IsInside() && Settings.Music == 70);

	Choice.Enter();
	Choice.Change(Settings, -1);
	TestTrue(TEXT("Musikken foerst, ett steg ned"), Settings.Music == 70 - FMenyInnstillinger::VolumeStep && Settings.Effects == 100);
	Choice.Move(-1);
	TestEqual(TEXT("Stopper oeverst"), Choice.GetMarked(), 0);
	Choice.Move(1);
	Choice.Change(Settings, 1);
	TestEqual(TEXT("Lyden gaar ikke over 100"), Settings.Effects, 100);
	Choice.Move(1);
	Choice.Change(Settings, -1);
	TestEqual(TEXT("Risting"), Settings.ScreenShake, 100 - FMenyInnstillinger::VolumeStep);

	Choice.Move(5);
	TestTrue(TEXT("Stopper nederst, paa skadetallene"), FHurtigValg::GetRow(Choice.GetMarked()) == EMenyinnstilling::DamageNumbers);
	Choice.Change(Settings, 1);
	TestTrue(TEXT("Alt paa: hoeyre endrer ingenting"), Settings.DamageNumbers == EMenyskadetall::Big);
	Choice.Change(Settings, -1);
	Choice.Change(Settings, -1);
	TestTrue(TEXT("Venstre slaar av, og blir der"), Settings.DamageNumbers == EMenyskadetall::Off);
	Choice.Change(Settings, 1);
	TestTrue(TEXT("Paa igjen med det spilleren hadde"), Settings.DamageNumbers == EMenyskadetall::Big);

	Choice.Leave();
	TestFalse(TEXT("Tilbake i listen"), Choice.IsInside());
	FHurtigValg Fresh;
	Settings.DamageNumbers = EMenyskadetall::Off;
	Fresh.Toggle(Settings);
	TestTrue(TEXT("Var de av fra foer, vises alle"), Settings.DamageNumbers == EMenyskadetall::All);
	return true;
}

#endif
