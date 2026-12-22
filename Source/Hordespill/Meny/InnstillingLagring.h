#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "MenyInnstillinger.h"
#include "MenyTaster.h"
#include "InnstillingLagring.generated.h"

/**
 * Lagrer innstillingene i GameUserSettings.ini. Unreal tar seg av skjerm og grafikk, vi legger til lyden.
 * Settes som GameUserSettingsClassName i Config/DefaultEngine.ini.
 */
UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class HORDESPILL_API UInnstillingLagring : public UGameUserSettings
{
	GENERATED_BODY()

public:
	/** null hvis motoren bruker en annen klasse. */
	static UInnstillingLagring* Get();
	/** Tastene som gjelder naa. Standarden hvis motoren bruker en annen klasse. */
	static const FMenyTaster& GetCurrentKeys();

	/** 0 til 1, ferdig ganget med Master. Lydene spilles av med disse. */
	float GetMusicVolume() const { return MasterVolume * MusicVolume / 10000.f; }
	float GetEffectsVolume() const { return MasterVolume * EffectsVolume / 10000.f; }
	/** Lyder som alt spilles, maa hente volumet paa nytt. */
	FSimpleMulticastDelegate OnVolumeChanged;

	FMenyInnstillinger Read() const;
	/** Gjelder med en gang. Lagres foerst med SaveSettings. */
	void SetVolumes(const FMenyInnstillinger& Wanted);
	EMenyskadetall GetDamageNumbers() const { return static_cast<EMenyskadetall>(DamageNumbers); }
	/** Gjelder med en gang. Lagres foerst med SaveSettings. */
	void SetDamageNumbers(EMenyskadetall Wanted) { DamageNumbers = static_cast<int32>(Wanted); }
	/** Risting, kamera, tekststoerrelse, skadetall og pause uten fokus. Gjelder med en gang. Lagres foerst med SaveSettings. */
	void SetGameplay(const FMenyInnstillinger& Wanted);
	/** 0 til 1. */
	float GetScreenShake() const { return ScreenShake / 100.f; }
	float GetCameraScale() const { return FMenyInnstillinger::GetCameraScale(CameraDistance); }
	/** Vinduet har ikke fokus, og spilleren vil at runden skal vente. */
	static bool IsAway();
	const FMenyTaster& GetKeys() const { return Keys; }
	/** Gjelder med en gang. Lagres foerst med SaveSettings. */
	void SetKeys(const FMenyTaster& Wanted);
	FSimpleMulticastDelegate OnKeysChanged;
	const FHudPlass& GetPlaces() const { return Places; }
	/** Gjelder med en gang. Lagres foerst med SaveSettings. */
	void SetPlaces(const FHudPlass& Wanted);
	/** Tar i bruk skjerm og grafikk, og lagrer alt. */
	void ApplyVideo(const FMenyInnstillinger& Wanted);

	virtual void LoadSettings(bool bForceReload = false) override;
	virtual void SetToDefaults() override;
	/** Oedelagte tall i filen skal verken stoppe spillet eller gi for hoey lyd. */
	void LimitValues();

private:
	friend struct FInnstillingTestAccess;

	/** Prosent. */
	UPROPERTY(Config) int32 MasterVolume = 100;
	UPROPERTY(Config) int32 MusicVolume = 70;
	UPROPERTY(Config) int32 EffectsVolume = 100;
	/** EMenyskadetall. */
	UPROPERTY(Config) int32 DamageNumbers = 0;
	/** Prosent. */
	UPROPERTY(Config) int32 ScreenShake = 100;
	UPROPERTY(Config) int32 CameraDistance = 1;
	UPROPERTY(Config) int32 TextSize = 1;
	UPROPERTY(Config) bool bAutoPause = true;
	/** Bare taster som er byttet, se FMenyTaster::Save. */
	UPROPERTY(Config) TArray<FString> ChangedKeys;
	FMenyTaster Keys;
	/** Bare deler som er flyttet, se FHudPlass::Save. */
	UPROPERTY(Config) TArray<FString> MovedParts;
	FHudPlass Places;
};
