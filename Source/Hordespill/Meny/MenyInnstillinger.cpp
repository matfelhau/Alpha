#include "MenyInnstillinger.h"

#include "../GameText.h"

namespace
{
	/** 0 (ingen grense) er den hoeyeste. */
	const int32 FrameLimits[] = { 60, 90, 120, 144, 165, 240, 0 };
}

int32 FMenyInnstillinger::GetVolume(EMenyinnstilling Row) const
{
	switch (Row)
	{
	case EMenyinnstilling::Master: return Master;
	case EMenyinnstilling::Music: return Music;
	case EMenyinnstilling::Effects: return Effects;
	default: return 0;
	}
}

void FMenyInnstillinger::SetVolume(EMenyinnstilling Row, int32 Percent)
{
	const int32 Value = FMath::Clamp(Percent, 0, 100);
	switch (Row)
	{
	case EMenyinnstilling::Master: Master = Value; break;
	case EMenyinnstilling::Music: Music = Value; break;
	case EMenyinnstilling::Effects: Effects = Value; break;
	default: break;
	}
}

void FMenyInnstillinger::Change(EMenyinnstilling Row, int32 Step, const TArray<FIntPoint>& Resolutions)
{
	if (Step == 0 || !IsEnabled(Row)) { return; }
	const int32 Direction = Step > 0 ? 1 : -1;
	switch (Row)
	{
	case EMenyinnstilling::Window:
		Window = static_cast<EMenyvindu>((static_cast<int32>(Window) + Direction + 3) % 3);
		break;
	case EMenyinnstilling::Resolution:
	{
		if (Resolutions.Num() == 0) { break; }
		const int32 Now = Resolutions.IndexOfByKey(Resolution);
		if (Now != INDEX_NONE)
		{
			Resolution = Resolutions[FMath::Clamp(Now + Direction, 0, Resolutions.Num() - 1)];
			break;
		}
		// En stoerrelse som ikke staar i listen, gaar til den naermeste.
		auto Distance = [this](const FIntPoint& Size) { return FMath::Abs(Size.X - Resolution.X) + FMath::Abs(Size.Y - Resolution.Y); };
		FIntPoint Best = Resolutions[0];
		for (const FIntPoint& Size : Resolutions) { if (Distance(Size) < Distance(Best)) { Best = Size; } }
		Resolution = Best;
		break;
	}
	case EMenyinnstilling::Quality:
		Quality = Quality < 0 ? 3 : FMath::Clamp(Quality + Direction, 0, 3);
		break;
	case EMenyinnstilling::VSync:
		bVSync = !bVSync;
		break;
	case EMenyinnstilling::FrameLimit:
	{
		const TConstArrayView<int32> Limits(FrameLimits);
		const int32 Found = Limits.Find(FrameLimit);
		const int32 Now = Found == INDEX_NONE ? Limits.Num() - 1 : Found;
		FrameLimit = Limits[FMath::Clamp(Now + Direction, 0, Limits.Num() - 1)];
		break;
	}
	case EMenyinnstilling::DamageNumbers:
		DamageNumbers = static_cast<EMenyskadetall>((static_cast<int32>(DamageNumbers) + Direction + 3) % 3);
		break;
	default:
		SetVolume(Row, GetVolume(Row) + Direction * VolumeStep);
		break;
	}
}

FString FMenyInnstillinger::GetValue(EMenyinnstilling Row) const
{
	switch (Row)
	{
	case EMenyinnstilling::Window:
		return Window == EMenyvindu::Fullscreen ? GameText::Fullscreen : Window == EMenyvindu::Borderless ? GameText::Borderless : GameText::Windowed;
	case EMenyinnstilling::Resolution:
		return IsEnabled(Row) ? FString::Printf(TEXT("%d \u00d7 %d"), Resolution.X, Resolution.Y) : FString(GameText::DesktopSize);
	case EMenyinnstilling::Quality:
	{
		static const TCHAR* const Names[] = { GameText::QualityLow, GameText::QualityMedium, GameText::QualityHigh, GameText::QualityUltra };
		return Quality >= 0 && Quality < 4 ? Names[Quality] : GameText::QualityCustom;
	}
	case EMenyinnstilling::VSync: return bVSync ? GameText::On : GameText::Off;
	case EMenyinnstilling::FrameLimit: return FrameLimit > 0 ? GameText::Fps(FrameLimit) : FString(GameText::Unlimited);
	case EMenyinnstilling::DamageNumbers:
		return DamageNumbers == EMenyskadetall::All ? GameText::AllHits : DamageNumbers == EMenyskadetall::Big ? GameText::BigHits : GameText::Off;
	default: return FString::Printf(TEXT("%d%%"), GetVolume(Row));
	}
}

bool FMenyInnstillinger::HasSameVideo(const FMenyInnstillinger& Other) const
{
	// Opploesningen betyr ingenting uten ramme.
	const bool bSameSize = Window == EMenyvindu::Borderless || Resolution == Other.Resolution;
	return Window == Other.Window && bSameSize && Quality == Other.Quality && bVSync == Other.bVSync && FrameLimit == Other.FrameLimit;
}
