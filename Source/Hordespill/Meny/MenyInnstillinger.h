#pragma once

#include "CoreMinimal.h"

/** Radene paa innstillingssiden, ovenfra og ned. */
enum class EMenyinnstilling : uint8 { Master, Music, Effects, Window, Resolution, Quality, VSync, FrameLimit, DamageNumbers };

enum class EMenyvindu : uint8 { Fullscreen, Borderless, Windowed };

/** Tallene over fiendene. Verdien lagres, saa rekkefoelgen kan ikke endres. */
enum class EMenyskadetall : uint8 { All, Big, Off };

/** Valgene paa innstillingssiden, uten Slate og lagring, saa de kan testes. Lagres av UInnstillingLagring. */
struct HORDESPILL_API FMenyInnstillinger
{
	static constexpr int32 NumRows = 9;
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
	EMenyskadetall DamageNumbers = EMenyskadetall::All;

	static bool IsVolume(EMenyinnstilling Row) { return Row <= EMenyinnstilling::Effects; }
	/** Uten ramme brukes alltid hele skjermen, saa opploesningen kan ikke velges. */
	bool IsEnabled(EMenyinnstilling Row) const { return Row != EMenyinnstilling::Resolution || Window != EMenyvindu::Borderless; }
	int32 GetVolume(EMenyinnstilling Row) const;
	/** Runder ikke av, men holder seg mellom 0 og 100. */
	void SetVolume(EMenyinnstilling Row, int32 Percent);
	/** Neste eller forrige verdi. Volum og lister stopper i endene, vindu og av/paa gaar rundt. Resolutions er sortert. */
	void Change(EMenyinnstilling Row, int32 Step, const TArray<FIntPoint>& Resolutions);
	/** Verdien slik den vises, paa engelsk. */
	FString GetValue(EMenyinnstilling Row) const;
	bool HasSameVolume(const FMenyInnstillinger& Other) const { return Master == Other.Master && Music == Other.Music && Effects == Other.Effects; }
	bool HasSameVideo(const FMenyInnstillinger& Other) const;
};
