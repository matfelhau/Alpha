#pragma once

#include "CoreMinimal.h"
#include "HudPlass.h"

enum class EMenyinnstilling : uint8
{
	Master, Music, Effects,
	Window, Resolution, Quality, VSync, FrameLimit, TextSize, Compare,
	DamageNumbers, ScreenShake, CameraDistance, AutoPause,
	/** Delene av skjermen under runden, i samme rekkefoelge som ERundedel. */
	KillStreak, Countdown, PickupFeed, Minimap, Callouts, Rings, QuietHud, Reactions, BigPull, NearMiss, MoveHud,
	/** Tastene. Bevegelse er en rad med fire taster. */
	Move, Ability1, Ability2, Helper1, Helper2, Training, Pause, Restart, ResetKeys,
	Count
};

/** Fanene i Settings, fra venstre. */
enum class EMenyinnstillingsfane : uint8 { Audio, Display, Controls, Gameplay, Count };

enum class EMenyvindu : uint8 { Fullscreen, Borderless, Windowed };

/** Tallene over fiendene. Verdien lagres, saa rekkefoelgen kan ikke endres. */
enum class EMenyskadetall : uint8 { All, Big, Off };

/** Valgene paa innstillingssiden, uten Slate og lagring, saa de kan testes. Lagres av UInnstillingLagring. */
struct HORDESPILL_API FMenyInnstillinger
{
	static constexpr int32 NumRows = static_cast<int32>(EMenyinnstilling::Count);
	static constexpr int32 NumParts = static_cast<int32>(EMenyinnstilling::NearMiss) - static_cast<int32>(EMenyinnstilling::KillStreak) + 1;
	static constexpr int32 VolumeStep = 5;

	/** Volum i prosent, 0 til 100. */
	int32 Master = 100;
	int32 Music = 70;
	int32 Effects = 100;
	EMenyvindu Window = EMenyvindu::Borderless;
	FIntPoint Resolution = FIntPoint(1920, 1080);
	/** 0 = Low til 3 = Ultra. -1 = egne verdier som ikke er valgt her. */
	int32 Quality = 3;
	bool bVSync = false;
	/** Bilder i sekundet, 0 = ingen grense. */
	int32 FrameLimit = 0;
	/** 0 = Small, 1 = Medium, 2 = Large. */
	int32 TextSize = 1;
	EMenyskadetall DamageNumbers = EMenyskadetall::All;
	/** Prosent. */
	int32 ScreenShake = 100;
	/** 0 = Close, 1 = Normal, 2 = Far. */
	int32 CameraDistance = 1;
	/** Stopper runden naar vinduet mister fokus. */
	bool bAutoPause = true;
	/** Hvor delene av skjermen under runden staar. */
	FHudPlass Places;
	bool Parts[NumParts] = { true, true, true, true, true, true, true, true, true, true };

	/** Radene paa en fane, ovenfra og ned. */
	static TArray<EMenyinnstilling> GetRows(EMenyinnstillingsfane Tab);
	/** Plassen i Parts, eller INDEX_NONE. */
	static int32 GetPart(EMenyinnstilling Row) { return Row >= EMenyinnstilling::KillStreak && Row <= EMenyinnstilling::NearMiss ? static_cast<int32>(Row) - static_cast<int32>(EMenyinnstilling::KillStreak) : INDEX_NONE; }
	/** Ganges med avstanden til kameraet. */
	static float GetCameraScale(int32 Distance);
	/** Ganges med skriftstoerrelsen. */
	static float GetTextScale(int32 Size);

	/** Har en skyver fra 0 til 100. */
	static bool IsPercent(EMenyinnstilling Row) { return Row <= EMenyinnstilling::Effects || Row == EMenyinnstilling::ScreenShake; }
	/** Maa tas i bruk med Apply. Resten virker med en gang. */
	static bool IsVideo(EMenyinnstilling Row) { return Row >= EMenyinnstilling::Window && Row <= EMenyinnstilling::FrameLimit; }
	/** Uten ramme brukes alltid hele skjermen, saa opploesningen kan ikke velges. */
	bool IsEnabled(EMenyinnstilling Row) const { return Row != EMenyinnstilling::Resolution || Window != EMenyvindu::Borderless; }
	int32 GetVolume(EMenyinnstilling Row) const;
	/** Runder ikke av, men holder seg mellom 0 og 100. */
	void SetVolume(EMenyinnstilling Row, int32 Percent);
	/** Neste eller forrige verdi. Skyvere, opploesning, kvalitet og bilder i sekundet stopper i endene, resten gaar rundt. Resolutions er sortert. */
	void Change(EMenyinnstilling Row, int32 Step, const TArray<FIntPoint>& Resolutions);
	/** Verdien slik den vises, paa engelsk. */
	FString GetValue(EMenyinnstilling Row) const;
	bool HasSameVolume(const FMenyInnstillinger& Other) const { return Master == Other.Master && Music == Other.Music && Effects == Other.Effects; }
	bool HasSameVideo(const FMenyInnstillinger& Other) const;
};
