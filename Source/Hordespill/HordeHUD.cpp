#include "HordeHUD.h"

#include "BossManager.h"
#include "GameText.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HordeGameMode.h"
#include "HordeManager.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "Meny/MenyActor.h"
#include "Misc/App.h"
#include "PickupManager.h"

namespace HordeHUDPriv
{
	constexpr float HintSeconds = 8.f;
	constexpr float LowHealth = 0.35f;

	FLinearColor Tinted(const FColor& Base, float Alpha)
	{
		return FLinearColor(Base).CopyWithNewOpacity(Alpha);
	}

	FString Clock(float Seconds)
	{
		const int32 Total = FMath::Max(0, FMath::FloorToInt32(Seconds));
		return FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60);
	}
}

void AHordeHUD::DrawHUD()
{
	Super::DrawHUD();
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	if (!Canvas || !Ildri) { return; }
	const AMenyActor* Menu = GameMode->GetMenu();
	if (Menu && Menu->IsHidingMeters()) { return; }

	if (!HudFont)
	{
		HudFont = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
		if (!HudFont) { HudFont = GEngine->GetMediumFont(); }
	}
	ScreenW = Canvas->ClipX;
	ScreenH = Canvas->ClipY;
	Unit = FMath::Max(0.4f, FMath::Min(ScreenW / 1920.f, ScreenH / 1080.f));
	const float DeltaSeconds = GetWorld()->GetDeltaSeconds();

	// Skade ses paa at livet har sunket siden forrige rute.
	const float Health = Ildri->GetHealth();
	if (LastHealth >= 0.f && Health < LastHealth) { HurtFlash = 1.f; }
	else if (Health > LastHealth) { HurtFlash = 0.f; TrailHealth = Health; }
	LastHealth = Health;
	HurtFlash *= FMath::Exp(-4.f * DeltaSeconds);

	float Edge = HurtFlash * 0.55f;
	const float Fraction = Health / FMath::Max(1.f, Ildri->GetMaxHealth());
	if (Fraction < HordeHUDPriv::LowHealth && Ildri->IsAlive())
	{
		const float Danger = 1.f - Fraction / HordeHUDPriv::LowHealth;
		const float Pulse = 0.75f + 0.25f * FMath::Sin(static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds(), 1000.0)) * 5.f);
		Edge = FMath::Max(Edge, (0.18f + 0.27f * Danger) * Pulse);
	}
	if (Edge > 0.01f) { DrawEdges(FLinearColor(Hordespill::Red), Edge); }

	if (GameMode->IsRunOver())
	{
		DeathTime += DeltaSeconds;
		// Menyen har sin egen resultatskjerm.
		if (!Menu) { DrawDeathScreen(*GameMode); }
	}
	else
	{
		DeathTime = 0.f;
		DrawHealthBar(*Ildri, DeltaSeconds);
		DrawCounters(*GameMode);
		DrawExp(*GameMode, DeltaSeconds);
		DrawBoss(DeltaSeconds);
		DrawHint(GameMode->GetRunTime());
	}
	if (GetWorld()->IsPaused() && !(Menu && Menu->IsPaused()))
	{
		DrawRect(FLinearColor(0.02f, 0.01f, 0.03f, 0.6f), 0.f, 0.f, ScreenW, ScreenH);
		PutText(GameText::Paused, ScreenW * 0.5f, ScreenH * 0.44f, 54.f, HordeHUDPriv::Tinted(Hordespill::Cream, 1.f), true, true);
		PutText(GameText::ClickToPlay, ScreenW * 0.5f, ScreenH * 0.53f, 22.f, HordeHUDPriv::Tinted(Hordespill::Gold, 1.f), true, false);
	}
	DrawFps();
}

void AHordeHUD::PutText(const FString& Line, float X, float Y, float Size, const FLinearColor& Tint, bool bCentre, bool bBold)
{
	if (!HudFont || Line.IsEmpty() || Tint.A <= 0.f) { return; }
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Line), HudFont.Get(), Tint);
	const float Points = FMath::Max(8.f, FMath::RoundToFloat(Size * Unit));
	if (HudFont->FontCacheType == EFontCacheType::Runtime)
	{
		// Ekte skriftstoerrelse i stedet for skalering, saa stor tekst blir skarp.
		Item.SlateFontInfo = HudFont->GetLegacySlateFontInfo();
		Item.SlateFontInfo->Size = Points;
		Item.SlateFontInfo->TypefaceFontName = bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular"));
	}
	else
	{
		const float Scale = Points * 1.5f / FMath::Max(1.f, HudFont->GetMaxCharHeight());
		Item.Scale = FVector2D(Scale, Scale);
	}
	Item.bCentreX = bCentre;
	Item.bCentreY = true;
	const float ShadowSize = FMath::Max(1.f, Size * Unit * 0.07f);
	Item.EnableShadow(HordeHUDPriv::Tinted(Hordespill::Navy, 1.f) * 0.35f, FVector2D(ShadowSize, ShadowSize));
	Canvas->DrawItem(Item);
}

void AHordeHUD::DrawHealthBar(const AIldriPawn& Ildri, float DeltaSeconds)
{
	using namespace HordeHUDPriv;
	const float MaxHealth = FMath::Max(1.f, Ildri.GetMaxHealth());
	const float Health = Ildri.GetHealth();
	if (HurtFlash < 0.35f) { TrailHealth = FMath::Lerp(TrailHealth, Health, 1.f - FMath::Exp(-7.f * DeltaSeconds)); }
	TrailHealth = FMath::Clamp(TrailHealth, Health, MaxHealth);

	const float Width = 520.f * Unit;
	const float Height = 26.f * Unit;
	const float Left = (ScreenW - Width) * 0.5f;
	const float Top = ScreenH - 78.f * Unit;
	const float Gold = FMath::Max(1.f, 2.f * Unit);
	const float Gap = 3.f * Unit;
	const float Outer = Gold + Gap;

	DrawRect(Tinted(Hordespill::Gold, 1.f), Left - Outer, Top - Outer, Width + 2.f * Outer, Height + 2.f * Outer);
	DrawRect(Tinted(Hordespill::Navy, 1.f), Left - Gap, Top - Gap, Width + 2.f * Gap, Height + 2.f * Gap);
	DrawRect(Tinted(Hordespill::Yellow, 1.f), Left, Top, Width * TrailHealth / MaxHealth, Height);

	const float Fill = Width * Health / MaxHealth;
	const FLinearColor Base = FMath::Lerp(FLinearColor(Hordespill::Red), FLinearColor(Hordespill::Cream), HurtFlash * 0.7f);
	DrawRect(Base, Left, Top, Fill, Height);
	DrawRect(Tinted(Hordespill::Orange, 0.75f), Left, Top, Fill, Height * 0.42f);

	const FString Numbers = FString::Printf(TEXT("%d / %d"), FMath::CeilToInt32(Health), FMath::RoundToInt32(MaxHealth));
	PutText(Numbers, ScreenW * 0.5f, Top + Height * 0.5f, 14.f, Tinted(Hordespill::Cream, 1.f), true, true);
}

void AHordeHUD::DrawCounters(const AHordeGameMode& GameMode)
{
	using namespace HordeHUDPriv;
	PutText(Clock(GameMode.GetRunTime()), ScreenW * 0.5f, 52.f * Unit, 38.f, Tinted(Hordespill::Cream, 1.f), true, true);

	const AHordeManager* Horde = GameMode.GetHorde();
	if (!Horde) { return; }
	const float X = 40.f * Unit;
	const float ValueX = 150.f * Unit;
	PutText(GameText::Kills, X, 46.f * Unit, 17.f, Tinted(Hordespill::Cream, 1.f), false, false);
	PutText(FString::FromInt(Horde->GetKillCount()), ValueX, 46.f * Unit, 24.f, Tinted(Hordespill::Cream, 1.f), false, true);
	PutText(GameText::Enemies, X, 86.f * Unit, 17.f, Tinted(Hordespill::Cream, 1.f), false, false);
	PutText(FString::FromInt(Horde->GetAliveCount()), ValueX, 86.f * Unit, 24.f, Tinted(Hordespill::Cream, 1.f), false, true);
}

void AHordeHUD::DrawExp(const AHordeGameMode& GameMode, float DeltaSeconds)
{
	using namespace HordeHUDPriv;
	const APickupManager* Pickups = GameMode.GetPickups();
	if (!Pickups) { return; }
	const FExpProgress& Progress = Pickups->GetProgress();
	const float Since = Pickups->GetTimeSinceLevelUp();
	const float Target = Progress.GetFraction();
	// Glir oppover, men hopper til null ved nytt nivaa.
	ShownExp = Target < ShownExp ? Target : FMath::Lerp(ShownExp, Target, 1.f - FMath::Exp(-14.f * DeltaSeconds));

	const float Height = 14.f * Unit;
	const FLinearColor Blue(FColor(0x5A, 0x9C, 0xFF));
	const float Flash = FMath::Clamp(1.f - Since / 0.8f, 0.f, 1.f);
	DrawRect(Tinted(Hordespill::Navy, 0.85f), 0.f, 0.f, ScreenW, Height);
	DrawRect(FMath::Lerp(Blue, FLinearColor(Hordespill::Yellow), Flash), 0.f, 0.f, ScreenW * FMath::Max(ShownExp, Flash), Height * 0.8f);
	DrawRect(Tinted(Hordespill::Gold, 1.f), 0.f, Height, ScreenW, FMath::Max(1.f, 2.f * Unit));

	PutText(GameText::LevelNumber(Progress.GetLevel()), ScreenW * 0.5f, 96.f * Unit, 20.f, Tinted(Hordespill::Cream, 1.f), true, true);
	// Kortene har sin egen overskrift. Ropet kommer naar runden gaar videre.
	const AMenyActor* Menu = GameMode.GetMenu();
	const float Shout = Menu && Menu->IsPaused() ? 0.f : FMath::Clamp((1.6f - Since) / 0.4f, 0.f, 1.f);
	if (Shout > 0.f)
	{
		const float Pop = 1.f + 0.35f * FMath::Exp(-Since * 9.f);
		PutText(GameText::LevelUp(Progress.GetLevel()), ScreenW * 0.5f, ScreenH * 0.27f, 52.f * Pop, Tinted(Hordespill::Yellow, Shout), true, true);
	}
}

void AHordeHUD::DrawBoss(float DeltaSeconds)
{
	using namespace HordeHUDPriv;
	if (!Bosses)
	{
		for (TActorIterator<ABossManager> It(GetWorld()); It; ++It)
		{
			Bosses = *It;
			break;
		}
		if (!Bosses) { return; }
	}

	FString Name;
	float Fraction = 0.f;
	if (Bosses->GetBossBar(Name, Fraction))
	{
		// Fylles opp naar bossen kommer.
		if (ShownBoss <= 0.f) { TrailBoss = 0.f; }
		ShownBoss = FMath::Min(1.f, ShownBoss + DeltaSeconds * 1.6f);
		const float Fill = FMath::Min(Fraction, ShownBoss);
		TrailBoss = FMath::Max(Fill, FMath::Lerp(TrailBoss, Fill, 1.f - FMath::Exp(-3.5f * DeltaSeconds)));

		const float Width = 640.f * Unit;
		const float Height = 16.f * Unit;
		const float Left = (ScreenW - Width) * 0.5f;
		const float Top = 154.f * Unit;
		const float Gold = FMath::Max(1.f, 2.f * Unit);
		const float Gap = 3.f * Unit;
		const float Outer = Gold + Gap;
		PutText(Name, ScreenW * 0.5f, 132.f * Unit, 22.f, Tinted(Hordespill::Gold, ShownBoss), true, true);
		DrawRect(Tinted(Hordespill::Gold, ShownBoss), Left - Outer, Top - Outer, Width + 2.f * Outer, Height + 2.f * Outer);
		DrawRect(Tinted(Hordespill::Navy, 1.f), Left - Gap, Top - Gap, Width + 2.f * Gap, Height + 2.f * Gap);
		DrawRect(Tinted(Hordespill::Yellow, 1.f), Left, Top, Width * TrailBoss, Height);
		DrawRect(Tinted(Hordespill::Red, 1.f), Left, Top, Width * Fill, Height);
		DrawRect(Tinted(Hordespill::Orange, 0.75f), Left, Top, Width * Fill, Height * 0.42f);
		// Under dette merket blir den farligere.
		DrawRect(Tinted(Hordespill::Gold, 1.f), Left + Width * 0.5f - Gold * 0.5f, Top, Gold, Height);
	}
	else { ShownBoss = 0.f; }

	FString Warning;
	const float Strength = Bosses->GetAnnouncement(Warning);
	if (Strength > 0.f)
	{
		const float Pulse = 0.85f + 0.15f * FMath::Sin(static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds(), 1000.0)) * 7.f);
		const float Y = ScreenH * 0.21f;
		PutText(Warning, ScreenW * 0.5f, Y, 46.f, Tinted(Hordespill::Orange, Strength * Pulse), true, true);
		const float Line = 460.f * Unit * Strength;
		DrawRect(Tinted(Hordespill::Gold, Strength), (ScreenW - Line) * 0.5f, Y + 38.f * Unit, Line, FMath::Max(1.f, 3.f * Unit));
	}
}

void AHordeHUD::DrawFps()
{
	// Snitt over et halvt sekund, saa tallet er lesbart.
	FpsSeconds += static_cast<float>(FApp::GetDeltaTime());
	++FpsFrames;
	if (FpsSeconds >= 0.5f)
	{
		ShownFps = FMath::RoundToInt32(FpsFrames / FpsSeconds);
		FpsSeconds = 0.f;
		FpsFrames = 0;
	}
	if (ShownFps > 0)
	{
		PutText(GameText::Fps(ShownFps), ScreenW - 60.f * Unit, 28.f * Unit, 12.f, HordeHUDPriv::Tinted(Hordespill::Cream, 0.65f), true, false);
	}
}

void AHordeHUD::DrawHint(float RunTime)
{
	using namespace HordeHUDPriv;
	const float Alpha = FMath::Clamp(HintSeconds - RunTime, 0.f, 1.f);
	if (Alpha <= 0.f) { return; }
	PutText(GameText::MoveHint,
		ScreenW * 0.5f, ScreenH - 158.f * Unit, 18.f, Tinted(Hordespill::Cream, Alpha), true, true);
	PutText(GameText::KeyHint,
		ScreenW * 0.5f, ScreenH - 124.f * Unit, 14.f, Tinted(Hordespill::Yellow, Alpha), true, false);
}

void AHordeHUD::DrawEdges(const FLinearColor& Tint, float Strength)
{
	constexpr int32 Strips = 18;
	const float Step = ScreenH * 0.16f / Strips;
	for (int32 Index = 0; Index < Strips; ++Index)
	{
		const float Fade = 1.f - static_cast<float>(Index) / Strips;
		const FLinearColor Shade = Tint.CopyWithNewOpacity(FMath::Clamp(Strength * Fade * Fade, 0.f, 1.f));
		const float Offset = Index * Step;
		DrawRect(Shade, 0.f, Offset, ScreenW, Step);
		DrawRect(Shade, 0.f, ScreenH - Offset - Step, ScreenW, Step);
		DrawRect(Shade, Offset, 0.f, Step, ScreenH);
		DrawRect(Shade, ScreenW - Offset - Step, 0.f, Step, ScreenH);
	}
}

void AHordeHUD::DrawDeathScreen(const AHordeGameMode& GameMode)
{
	using namespace HordeHUDPriv;
	const float Veil = FMath::Clamp(DeathTime / 0.6f, 0.f, 1.f);
	const float Title = FMath::Clamp((DeathTime - 0.15f) / 0.35f, 0.f, 1.f);
	const float Details = FMath::Clamp((DeathTime - 0.35f) / 0.35f, 0.f, 1.f);
	const float CentreX = ScreenW * 0.5f;
	const float CentreY = ScreenH * 0.5f;

	const FLinearColor Dark = FLinearColor(Hordespill::Navy) * 0.35f;
	DrawRect(Dark.CopyWithNewOpacity(0.78f * Veil), 0.f, 0.f, ScreenW, ScreenH);

	PutText(GameText::Defeat, CentreX, CentreY - 130.f * Unit, 72.f, Tinted(Hordespill::Orange, Title), true, true);
	const float LineWidth = 420.f * Unit * Title;
	DrawRect(Tinted(Hordespill::Gold, Title), CentreX - LineWidth * 0.5f, CentreY - 58.f * Unit, LineWidth, FMath::Max(1.f, 3.f * Unit));

	const AHordeManager* Horde = GameMode.GetHorde();
	const int32 Kills = Horde ? Horde->GetKillCount() : 0;
	const float ColumnOffset = 190.f * Unit;
	if (const APickupManager* Pickups = GameMode.GetPickups())
	{
		PutText(GameText::Level, CentreX, CentreY - 14.f * Unit, 18.f, Tinted(Hordespill::Gold, Details), true, false);
		PutText(FString::FromInt(Pickups->GetProgress().GetLevel()), CentreX, CentreY + 32.f * Unit, 36.f, Tinted(Hordespill::Cream, Details), true, true);
	}
	PutText(GameText::Time, CentreX - ColumnOffset, CentreY - 14.f * Unit, 18.f, Tinted(Hordespill::Gold, Details), true, false);
	PutText(Clock(GameMode.GetRunTime()), CentreX - ColumnOffset, CentreY + 32.f * Unit, 36.f, Tinted(Hordespill::Cream, Details), true, true);
	PutText(GameText::Kills, CentreX + ColumnOffset, CentreY - 14.f * Unit, 18.f, Tinted(Hordespill::Gold, Details), true, false);
	PutText(FString::FromInt(Kills), CentreX + ColumnOffset, CentreY + 32.f * Unit, 36.f, Tinted(Hordespill::Cream, Details), true, true);

	const float Pulse = 0.8f + 0.2f * FMath::Sin(DeathTime * 4.f);
	PutText(GameText::PressRestart, CentreX, CentreY + 130.f * Unit, 24.f, Tinted(Hordespill::Yellow, Details * Pulse), true, true);
}
