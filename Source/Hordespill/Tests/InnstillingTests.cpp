#include "../GameText.h"
#include "../Meny/InnstillingLagring.h"
#include "../Meny/MenyFlyt.h"
#include "../Meny/MenyInnstillinger.h"
#include "../Meny/MenyTaster.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

struct FInnstillingTestAccess
{
	static void SetRaw(UInnstillingLagring& Storage, int32 Master, int32 Music, int32 Effects, int32 DamageNumbers)
	{
		Storage.MasterVolume = Master;
		Storage.MusicVolume = Music;
		Storage.EffectsVolume = Effects;
		Storage.DamageNumbers = DamageNumbers;
	}
	/** Det LoadSettings gjoer etter at filen er lest. */
	static void ReadKeys(UInnstillingLagring& Storage) { Storage.Keys.Load(Storage.ChangedKeys); }
};

namespace InnstillingTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInnstillingFlytTest, "Hordespill.Innstillinger.FraMenyOgPause", InnstillingTest::Flags)
bool FInnstillingFlytTest::RunTest(const FString&)
{
	FMenyFlyt Flow;
	Flow.Confirm();
	Flow.Choose(EMenyvalg::Settings);
	TestTrue(TEXT("Aapnes fra hovedmenyen foer runden"), Flow.GetSide() == EMenyside::Settings && Flow.IsBeforeRun() && !Flow.IsHoldingRun());
	Flow.Move(-1);
	TestEqual(TEXT("Rundt til den siste raden"), Flow.GetMarked(), FMenyInnstillinger::GetRows(EMenyinnstillingsfane::Audio).Num() - 1);
	Flow.MoveTab(1);
	TestTrue(TEXT("Neste fane starter paa den foerste raden"), Flow.GetSettingsTab() == EMenyinnstillingsfane::Display && Flow.GetMarked() == 0);
	Flow.MoveTab(-1);
	Flow.MoveTab(-1);
	TestTrue(TEXT("Rundt til den siste fanen"), Flow.GetSettingsTab() == EMenyinnstillingsfane::Gameplay);
	Flow.Back();
	TestTrue(TEXT("Tilbake til hovedmenyen med Settings markert"), Flow.GetSide() == EMenyside::Main && FMenyFlyt::GetChoices(EMenyside::Main)[Flow.GetMarked()] == EMenyvalg::Settings);

	Flow.StartRun();
	Flow.FinishEntering();
	Flow.OfferUpgrade(3);
	Flow.Back();
	Flow.Choose(EMenyvalg::Settings);
	TestTrue(TEXT("Fra pausen staar runden stille"), Flow.IsHoldingRun() && !Flow.IsBeforeRun());
	TestTrue(TEXT("Tilbake til pausen"), Flow.Back() == EMenyhandling::None && Flow.GetSide() == EMenyside::Paused);
	Flow.Back();
	TestTrue(TEXT("Kortene venter fortsatt"), Flow.GetSide() == EMenyside::Upgrade);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInnstillingGrenseTest, "Hordespill.Innstillinger.VerdierOgGrenser", InnstillingTest::Flags)
bool FInnstillingGrenseTest::RunTest(const FString&)
{
	const TArray<FIntPoint> Sizes = { FIntPoint(1280, 720), FIntPoint(1920, 1080), FIntPoint(2560, 1440) };
	FMenyInnstillinger Values;
	for (int32 Step = 0; Step < 30; ++Step) { Values.Change(EMenyinnstilling::Master, -1, Sizes); }
	TestEqual(TEXT("Volumet stopper paa 0"), Values.Master, 0);
	Values.SetVolume(EMenyinnstilling::Effects, 900);
	TestEqual(TEXT("Volumet stopper paa 100"), Values.Effects, 100);

	Values.Window = EMenyvindu::Borderless;
	Values.Change(EMenyinnstilling::Resolution, 1, Sizes);
	TestEqual(TEXT("Opploesningen er laast uten ramme"), Values.Resolution, FIntPoint(1920, 1080));
	Values.Change(EMenyinnstilling::Window, 1, Sizes);
	TestTrue(TEXT("Vindu"), Values.Window == EMenyvindu::Windowed);
	Values.Change(EMenyinnstilling::Resolution, 1, Sizes);
	Values.Change(EMenyinnstilling::Resolution, 1, Sizes);
	TestEqual(TEXT("Stopper paa den stoerste"), Values.Resolution, FIntPoint(2560, 1440));
	Values.Resolution = FIntPoint(1900, 1000);
	Values.Change(EMenyinnstilling::Resolution, 1, Sizes);
	TestEqual(TEXT("En ukjent stoerrelse gaar til den naermeste"), Values.Resolution, FIntPoint(1920, 1080));
	Values.Change(EMenyinnstilling::Resolution, 1, {});
	TestEqual(TEXT("Uten liste endres ingenting"), Values.Resolution, FIntPoint(1920, 1080));

	Values.Quality = -1;
	TestEqual(TEXT("Egne verdier"), Values.GetValue(EMenyinnstilling::Quality), FString(GameText::QualityCustom));
	Values.Change(EMenyinnstilling::Quality, -1, Sizes);
	TestEqual(TEXT("Fra egne verdier til Ultra"), Values.Quality, 3);
	Values.FrameLimit = 0;
	Values.Change(EMenyinnstilling::FrameLimit, 1, Sizes);
	TestEqual(TEXT("Ingen grense er hoeyest"), Values.FrameLimit, 0);
	Values.Change(EMenyinnstilling::FrameLimit, -1, Sizes);
	TestEqual(TEXT("Neste er 240"), Values.FrameLimit, 240);

	Values.Change(EMenyinnstilling::DamageNumbers, 1, Sizes);
	TestEqual(TEXT("Etter All kommer Big hits"), Values.GetValue(EMenyinnstilling::DamageNumbers), FString(GameText::BigHits));
	Values.Change(EMenyinnstilling::DamageNumbers, 1, Sizes);
	Values.Change(EMenyinnstilling::DamageNumbers, 1, Sizes);
	TestTrue(TEXT("Rundt til All igjen"), Values.DamageNumbers == EMenyskadetall::All);

	Values.Change(EMenyinnstilling::CameraDistance, 1, Sizes);
	TestEqual(TEXT("Etter Normal kommer Far"), Values.GetValue(EMenyinnstilling::CameraDistance), FString(GameText::CameraFar));
	Values.Change(EMenyinnstilling::CameraDistance, 1, Sizes);
	TestEqual(TEXT("Saa rundt til Close"), Values.CameraDistance, 0);
	TestEqual(TEXT("Normal endrer ikke kameraet"), FMenyInnstillinger::GetCameraScale(1), 1.f);
	TestTrue(TEXT("Close er naermere og Far lenger unna"), FMenyInnstillinger::GetCameraScale(0) < 1.f && FMenyInnstillinger::GetCameraScale(2) > 1.f);
	Values.Change(EMenyinnstilling::TextSize, -1, Sizes);
	TestTrue(TEXT("Mindre tekst"), Values.TextSize == 0 && FMenyInnstillinger::GetTextScale(Values.TextSize) < 1.f);
	Values.Change(EMenyinnstilling::ScreenShake, -1, Sizes);
	TestEqual(TEXT("Ristingen er i prosent"), Values.GetValue(EMenyinnstilling::ScreenShake), FString(TEXT("95%")));
	Values.Change(EMenyinnstilling::Minimap, 1, Sizes);
	const int32 Minimap = FMenyInnstillinger::GetPart(EMenyinnstilling::Minimap);
	for (int32 Part = 0; Part < FMenyInnstillinger::NumParts; ++Part) { TestEqual(TEXT("Bare kartet er slaatt av"), Values.Parts[Part], Part != Minimap); }

	int32 Rows = 0;
	for (int32 Tab = 0; Tab < static_cast<int32>(EMenyinnstillingsfane::Count); ++Tab) { Rows += FMenyInnstillinger::GetRows(static_cast<EMenyinnstillingsfane>(Tab)).Num(); }
	TestEqual(TEXT("Hver rad staar paa en fane"), Rows, FMenyInnstillinger::NumRows);

	FMenyInnstillinger Other = Values;
	Other.SetVolume(EMenyinnstilling::Music, 10);
	TestTrue(TEXT("Volum er ikke skjerm"), Other.HasSameVideo(Values) && !Other.HasSameVolume(Values));
	Other.Change(EMenyinnstilling::VSync, 1, Sizes);
	TestFalse(TEXT("VSync er skjerm"), Other.HasSameVideo(Values));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInnstillingTasterTest, "Hordespill.Innstillinger.Taster", InnstillingTest::Flags)
bool FInnstillingTasterTest::RunTest(const FString&)
{
	FMenyTaster Keys;
	TestTrue(TEXT("Fra start er ingenting endret"), Keys.IsDefault() && Keys.GetMoveNames() == TEXT("WASD"));
	TestTrue(TEXT("En ledig tast"), Keys.Set(EMenytast::Ability1, false, EKeys::G) && !Keys.IsUsed(EKeys::Q));
	TestTrue(TEXT("En opptatt tast bytter plass"), Keys.Set(EMenytast::Ability2, false, EKeys::G) && Keys.Get(EMenytast::Ability1, false) == EKeys::E);
	TestFalse(TEXT("Esc er bare for pausen"), Keys.Set(EMenytast::Restart, false, EKeys::Escape));
	TestTrue(TEXT("Pausen kan flyttes"), Keys.Set(EMenytast::Pause, false, EKeys::P));
	TestTrue(TEXT("og tilbake"), Keys.Set(EMenytast::Pause, false, EKeys::Escape));
	TestFalse(TEXT("Pausen gir ikke Esc videre i et bytte"), Keys.Set(EMenytast::Pause, false, EKeys::R));
	TestFalse(TEXT("Alt tilhoerer vinduet"), Keys.Set(EMenytast::Ability1, false, EKeys::LeftAlt));
	TestFalse(TEXT("Musa er ikke en tast"), Keys.Set(EMenytast::Ability1, false, EKeys::LeftMouseButton));
	TestFalse(TEXT("Kontrolleren har sin egen kolonne"), Keys.Set(EMenytast::Ability1, false, EKeys::Gamepad_FaceButton_Left));
	TestFalse(TEXT("Stikken er bevegelse"), Keys.Set(EMenytast::Ability1, true, EKeys::Gamepad_LeftStick_Up));
	TestFalse(TEXT("Bevegelse paa kontroller kan ikke byttes"), Keys.Set(EMenytast::Up, true, EKeys::Gamepad_DPad_Up));
	TestTrue(TEXT("Knapper kan byttes"), Keys.Set(EMenytast::Ability1, true, EKeys::Gamepad_FaceButton_Top));
	TestTrue(TEXT("Lange navn faar mellomrom"), Keys.Set(EMenytast::Up, false, EKeys::SpaceBar) && Keys.GetMoveNames() == TEXT("Space A S D"));

	FMenyTaster Loaded;
	Loaded.Load(Keys.Save());
	for (int32 Action = 0; Action < FMenyTaster::Num; ++Action)
	{
		for (const bool bPad : { false, true }) { TestTrue(TEXT("Likt etter lagring"), Loaded.Get(static_cast<EMenytast>(Action), bPad) == Keys.Get(static_cast<EMenytast>(Action), bPad)); }
	}
	Loaded.Load({ TEXT("tull"), TEXT("Fly=G"), TEXT("Ability1=Finnesikke"), TEXT("Ability2=Escape") });
	TestTrue(TEXT("Det som ikke kan brukes, hoppes over"), Loaded.IsDefault());
	Loaded.Load({ TEXT("Ability1=G"), TEXT("Ability2=G") });
	TestTrue(TEXT("To like taster gir standarden"), Loaded.IsDefault());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInnstillingLagringTest, "Hordespill.Innstillinger.Lagring", InnstillingTest::Flags)
bool FInnstillingLagringTest::RunTest(const FString&)
{
	TestNotNull(TEXT("Spillet bruker denne klassen"), UInnstillingLagring::Get());

	// Egen fil, saa testen aldri roerer innstillingene til spilleren.
	const FString File = FConfigCacheIni::NormalizeConfigIniPath(FPaths::ConvertRelativePathToFull(FPaths::AutomationTransientDir() / TEXT("InnstillingTest.ini")));
	const FConfigFile Empty;
	GConfig->SetFile(File, &Empty);

	UInnstillingLagring* First = NewObject<UInnstillingLagring>();
	int32 Changes = 0;
	First->OnVolumeChanged.AddLambda([&Changes] { ++Changes; });
	FMenyInnstillinger Wanted;
	Wanted.Master = 50;
	Wanted.Music = 40;
	Wanted.Effects = 80;
	First->SetVolumes(Wanted);
	TestEqual(TEXT("Lydene faar beskjed"), Changes, 1);
	TestEqual(TEXT("Musikken er ganget med Master"), First->GetMusicVolume(), 0.2f);
	TestEqual(TEXT("Effektene er ganget med Master"), First->GetEffectsVolume(), 0.4f);
	Wanted.DamageNumbers = EMenyskadetall::Big;
	Wanted.ScreenShake = 35;
	Wanted.CameraDistance = 2;
	Wanted.TextSize = 0;
	Wanted.bAutoPause = false;
	First->SetGameplay(Wanted);
	int32 KeyChanges = 0;
	First->OnKeysChanged.AddLambda([&KeyChanges] { ++KeyChanges; });
	FMenyTaster Keys;
	Keys.Set(EMenytast::Ability1, false, EKeys::G);
	Keys.Set(EMenytast::Ability2, true, EKeys::Gamepad_FaceButton_Top);
	First->SetKeys(Keys);
	TestEqual(TEXT("Runden faar beskjed om nye taster"), KeyChanges, 1);
	First->SaveConfig(CPF_Config, *File, GConfig, false);

	UInnstillingLagring* Second = NewObject<UInnstillingLagring>();
	Second->LoadConfig(nullptr, *File);
	TestTrue(TEXT("Volumet er det samme etter en ny start"), Second->Read().HasSameVolume(Wanted));
	TestTrue(TEXT("Skadetallene ogsaa"), Second->GetDamageNumbers() == EMenyskadetall::Big);
	const FMenyInnstillinger Loaded = Second->Read();
	TestTrue(TEXT("Resten av Gameplay ogsaa"), Loaded.ScreenShake == 35 && Loaded.CameraDistance == 2 && Loaded.TextSize == 0 && !Loaded.bAutoPause);
	FInnstillingTestAccess::ReadKeys(*Second);
	TestTrue(TEXT("Tastene ogsaa"), Second->GetKeys().Get(EMenytast::Ability1, false) == EKeys::G && Second->GetKeys().Get(EMenytast::Ability2, true) == EKeys::Gamepad_FaceButton_Top);

	FInnstillingTestAccess::SetRaw(*Second, -30, 5000, 60, 7);
	Second->LimitValues();
	const FMenyInnstillinger Limited = Second->Read();
	TestTrue(TEXT("Oedelagte tall holdes mellom 0 og 100"), Limited.Master == 0 && Limited.Music == 100 && Limited.Effects == 60);
	TestTrue(TEXT("Et ukjent valg blir All"), Limited.DamageNumbers == EMenyskadetall::All);
	GConfig->UnloadFile(File);
	IFileManager::Get().Delete(*File);
	return true;
}

#endif
