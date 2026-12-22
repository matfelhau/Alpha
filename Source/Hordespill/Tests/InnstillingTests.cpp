#include "../GameText.h"
#include "../Meny/InnstillingLagring.h"
#include "../Meny/MenyFlyt.h"
#include "../Meny/MenyInnstillinger.h"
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
	TestEqual(TEXT("Rundt til den siste raden"), Flow.GetMarked(), FMenyInnstillinger::NumRows - 1);
	Flow.Back();
	TestTrue(TEXT("Tilbake til hovedmenyen med Settings markert"), Flow.GetSide() == EMenyside::Main && FMenyFlyt::GetChoices(EMenyside::Main)[Flow.GetMarked()] == EMenyvalg::Settings);

	Flow.Choose(EMenyvalg::Play);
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

	FMenyInnstillinger Other = Values;
	Other.SetVolume(EMenyinnstilling::Music, 10);
	TestTrue(TEXT("Volum er ikke skjerm"), Other.HasSameVideo(Values) && !Other.HasSameVolume(Values));
	Other.Change(EMenyinnstilling::VSync, 1, Sizes);
	TestFalse(TEXT("VSync er skjerm"), Other.HasSameVideo(Values));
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
	First->SetDamageNumbers(EMenyskadetall::Big);
	First->SaveConfig(CPF_Config, *File, GConfig, false);

	UInnstillingLagring* Second = NewObject<UInnstillingLagring>();
	Second->LoadConfig(nullptr, *File);
	TestTrue(TEXT("Volumet er det samme etter en ny start"), Second->Read().HasSameVolume(Wanted));
	TestTrue(TEXT("Skadetallene ogsaa"), Second->GetDamageNumbers() == EMenyskadetall::Big);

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
