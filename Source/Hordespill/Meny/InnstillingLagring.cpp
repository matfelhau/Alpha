#include "InnstillingLagring.h"

#include "GenericPlatform/GenericWindow.h"
#include "Misc/App.h"

UInnstillingLagring* UInnstillingLagring::Get()
{
	return Cast<UInnstillingLagring>(UGameUserSettings::GetGameUserSettings());
}

const FMenyTaster& UInnstillingLagring::GetCurrentKeys()
{
	static const FMenyTaster Defaults;
	const UInnstillingLagring* Storage = Get();
	return Storage ? Storage->GetKeys() : Defaults;
}

bool UInnstillingLagring::IsAway()
{
	const UInnstillingLagring* Storage = Get();
	return !FApp::HasFocus() && (!Storage || Storage->bAutoPause);
}

FMenyInnstillinger UInnstillingLagring::Read() const
{
	FMenyInnstillinger Values;
	Values.Master = MasterVolume;
	Values.Music = MusicVolume;
	Values.Effects = EffectsVolume;
	Values.DamageNumbers = GetDamageNumbers();
	Values.ScreenShake = ScreenShake;
	Values.CameraDistance = CameraDistance;
	Values.TextSize = TextSize;
	Values.bAutoPause = bAutoPause;
	Values.Places = Places;
	switch (GetFullscreenMode())
	{
	case EWindowMode::Fullscreen: Values.Window = EMenyvindu::Fullscreen; break;
	case EWindowMode::Windowed: Values.Window = EMenyvindu::Windowed; break;
	default: Values.Window = EMenyvindu::Borderless; break;
	}
	Values.Resolution = GetScreenResolution();
	Values.Quality = FMath::Min(GetOverallScalabilityLevel(), 3);
	Values.bVSync = IsVSyncEnabled();
	Values.FrameLimit = FMath::Max(0, FMath::RoundToInt32(GetFrameRateLimit()));
	return Values;
}

void UInnstillingLagring::SetVolumes(const FMenyInnstillinger& Wanted)
{
	MasterVolume = Wanted.Master;
	MusicVolume = Wanted.Music;
	EffectsVolume = Wanted.Effects;
	LimitValues();
	OnVolumeChanged.Broadcast();
}

void UInnstillingLagring::SetGameplay(const FMenyInnstillinger& Wanted)
{
	SetDamageNumbers(Wanted.DamageNumbers);
	ScreenShake = Wanted.ScreenShake;
	CameraDistance = Wanted.CameraDistance;
	TextSize = Wanted.TextSize;
	bAutoPause = Wanted.bAutoPause;
	LimitValues();
}

void UInnstillingLagring::SetKeys(const FMenyTaster& Wanted)
{
	Keys = Wanted;
	ChangedKeys = Keys.Save();
	OnKeysChanged.Broadcast();
}

void UInnstillingLagring::SetPlaces(const FHudPlass& Wanted)
{
	Places = Wanted;
	MovedParts = Places.Save();
}

void UInnstillingLagring::ApplyVideo(const FMenyInnstillinger& Wanted)
{
	const bool bBorderless = Wanted.Window == EMenyvindu::Borderless;
	SetFullscreenMode(Wanted.Window == EMenyvindu::Fullscreen ? EWindowMode::Fullscreen : bBorderless ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
	SetScreenResolution(bBorderless ? GetDesktopResolution() : Wanted.Resolution);
	// Grafikken roeres bare naar den er byttet, saa egne verdier ikke forsvinner.
	if (Wanted.Quality >= 0 && Wanted.Quality != Read().Quality) { SetOverallScalabilityLevel(Wanted.Quality); }
	SetVSyncEnabled(Wanted.bVSync);
	SetFrameRateLimit(static_cast<float>(Wanted.FrameLimit));
	ApplySettings(false);
	ConfirmVideoMode();
	SaveSettings();
}

void UInnstillingLagring::LoadSettings(bool bForceReload)
{
	Super::LoadSettings(bForceReload);
	LimitValues();
	Keys.Load(ChangedKeys);
	Places.Load(MovedParts);
}

void UInnstillingLagring::SetToDefaults()
{
	Super::SetToDefaults();
	const FMenyInnstillinger Defaults;
	MasterVolume = Defaults.Master;
	MusicVolume = Defaults.Music;
	EffectsVolume = Defaults.Effects;
	DamageNumbers = static_cast<int32>(Defaults.DamageNumbers);
	ScreenShake = Defaults.ScreenShake;
	CameraDistance = Defaults.CameraDistance;
	TextSize = Defaults.TextSize;
	bAutoPause = Defaults.bAutoPause;
	ChangedKeys.Reset();
	Keys = FMenyTaster();
	MovedParts.Reset();
	Places = FHudPlass();
}

void UInnstillingLagring::LimitValues()
{
	MasterVolume = FMath::Clamp(MasterVolume, 0, 100);
	MusicVolume = FMath::Clamp(MusicVolume, 0, 100);
	EffectsVolume = FMath::Clamp(EffectsVolume, 0, 100);
	ScreenShake = FMath::Clamp(ScreenShake, 0, 100);
	CameraDistance = FMath::Clamp(CameraDistance, 0, 2);
	TextSize = FMath::Clamp(TextSize, 0, 2);
	// Et ukjent valg blir det vanlige.
	if (DamageNumbers < 0 || DamageNumbers > static_cast<int32>(EMenyskadetall::Off)) { DamageNumbers = 0; }
}
