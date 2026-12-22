#include "HordeHUD.h"

#include "BossManager.h"
#include "ChestManager.h"
#include "GameText.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HordeGameMode.h"
#include "HordeManager.h"
#include "HordespillTypes.h"
#include "IldriPawn.h"
#include "Meny/InnstillingLagring.h"
#include "Meny/Lag/RundeLagLagring.h"
#include "Meny/Lag/RundeLagSystem.h"
#include "Meny/MenyActor.h"
#include "Meny/MenyStil.h"
#include "Meny/RundePil.h"
#include "Meny/RundeResultat.h"
#include "Meny/RundeTreff.h"
#include "Meny/RundeVisning.h"
#include "Meny/SRundeHud.h"
#include "Misc/App.h"
#include "PickupManager.h"
#include "Upgrades/HordeUpgrades.h"

namespace HordeHUDPriv
{
	constexpr float HintSeconds = 8.f;
	/** Saa ofte det letes etter en fiende i naerheten. */
	constexpr float NearSeconds = 0.2f;

	FLinearColor Tinted(const FColor& Base, float Alpha)
	{
		return FLinearColor(Base).CopyWithNewOpacity(Alpha);
	}
}

void AHordeHUD::BeginPlay()
{
	Super::BeginPlay();
	const TSharedRef<FRundeVisning> NewView = MakeShared<FRundeVisning>();
	View = NewView;
	if (!FApp::CanEverRender() || !GEngine || !GEngine->GameViewport) { return; }
	ExtraLayers = FRundeLagListe::Make();
	SAssignNew(Meters, SRundeHud, NewView).Layers(ExtraLayers);
	// Under menyene.
	GEngine->GameViewport->AddViewportWidgetContent(Meters.ToSharedRef(), 10);
}

void AHordeHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Meters && GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(Meters.ToSharedRef()); }
	Meters.Reset();
	Super::EndPlay(Reason);
}

void AHordeHUD::SetAbilities(const TArray<FRundeEvne>& Abilities)
{
	if (View) { View->Abilities = Abilities; }
}

void AHordeHUD::DrawHUD()
{
	Super::DrawHUD();
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	if (!Canvas || !Ildri || !View) { return; }
	const AMenyActor* Menu = GameMode->GetMenu();
	const bool bMenuHides = Menu && Menu->IsHidingMeters();
	// Rundens egen tid staar stille bak menyene, saa toningen bruker den ekte.
	const float Step = 6.f * static_cast<float>(FMath::Min(FApp::GetDeltaTime(), 0.1));
	View->Shown = bMenuHides || GameMode->IsRunOver() ? FMath::Max(0.f, View->Shown - Step) : FMath::Min(1.f, View->Shown + Step);
	if (const UInnstillingLagring* Storage = UInnstillingLagring::Get()) { View->Places = Storage->GetPlaces(); }
	CountFps();
	// Maalerne viker mens bossen presenteres.
	const AHordeManager* Horde = GameMode->GetHorde();
	View->Quiet = Horde && Horde->GetBosses() ? Horde->GetBosses()->GetMoments().GetTakeover() : 0.f;
	if (bMenuHides) { return; }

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
	else if (Health > LastHealth) { HurtFlash = 0.f; View->TrailHealth = Health; }
	LastHealth = Health;
	HurtFlash *= FMath::Exp(-4.f * DeltaSeconds);

	float Edge = HurtFlash * 0.55f;
	const float Danger = RundeFare::GetDanger(Health, Ildri->GetMaxHealth());
	View->Low = 0.f;
	if (Danger > 0.f)
	{
		const float Pulse = 0.75f + 0.25f * FMath::Sin(static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds(), 1000.0)) * 5.f);
		Edge = FMath::Max(Edge, (0.18f + 0.27f * Danger) * Pulse);
		View->Low = Pulse;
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
		ReadPlayer(*GameMode, *Ildri, DeltaSeconds);
		ReadHits(*Ildri, GameMode->GetRunTime());
		ReadNumbers(*GameMode);
		ReadPowerups(*GameMode);
		ReadBoss(*GameMode, DeltaSeconds);
		ReadArrows(*GameMode, *Ildri);
		ReadCalm(*GameMode, *Ildri, DeltaSeconds);
		ExtraLayers.Read({ *this, *GameMode, *Ildri, DeltaSeconds, FVector2f(ScreenW, ScreenH) });
		DrawLevelUp(*GameMode);
		DrawWarning(*GameMode);
		DrawHint(GameMode->GetRunTime());
	}
	const URundeLagSystem* Lag = URundeLagSystem::Get(this);
	if (GetWorld()->IsPaused() && !(Menu && Menu->IsPaused()) && !(Lag && Lag->IsCountingDown() && !UInnstillingLagring::IsAway()))
	{
		DrawRect(FLinearColor(0.02f, 0.01f, 0.03f, 0.6f), 0.f, 0.f, ScreenW, ScreenH);
		PutText(GameText::Paused, ScreenW * 0.5f, ScreenH * 0.44f, 54.f, HordeHUDPriv::Tinted(Hordespill::Cream, 1.f), true, true);
		PutText(GameText::ClickToPlay, ScreenW * 0.5f, ScreenH * 0.53f, 22.f, HordeHUDPriv::Tinted(Hordespill::Gold, 1.f), true, false);
	}
}

void AHordeHUD::PutText(const FString& Line, float X, float Y, float Size, const FLinearColor& Tint, bool bCentre, bool bBold)
{
	if (!HudFont || Line.IsEmpty() || Tint.A <= 0.f) { return; }
	FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Line), HudFont.Get(), Tint);
	const float Points = FMath::Max(8.f, FMath::RoundToFloat(Size * Unit));
	if (HudFont->FontCacheType == EFontCacheType::Runtime)
	{
		// Samme skrift som resten, i ekte stoerrelse saa stor tekst blir skarp.
		Item.SlateFontInfo = bBold ? MenyStil::Heading(Points, 20) : MenyStil::Body(Points);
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

void AHordeHUD::ReadPlayer(const AHordeGameMode& GameMode, const AIldriPawn& Ildri, float DeltaSeconds)
{
	View->MaxHealth = FMath::Max(1.f, Ildri.GetMaxHealth());
	View->Health = Ildri.GetHealth();
	View->Flash = HurtFlash;
	if (HurtFlash < 0.35f) { View->TrailHealth = FMath::Lerp(View->TrailHealth, View->Health, 1.f - FMath::Exp(-7.f * DeltaSeconds)); }
	View->TrailHealth = FMath::Clamp(View->TrailHealth, View->Health, View->MaxHealth);
	Healing.Update(View->Health, View->MaxHealth, DeltaSeconds);
	View->SettledHealth = Healing.GetSettled();
	View->Healed = Healing.GetAmount();
	View->HealedShown = Healing.GetShown();
	View->HealedRise = Healing.GetRise();
	View->Element = Ildri.GetElement();
	View->RunTime = GameMode.GetRunTime();
	if (const AHordeManager* Horde = GameMode.GetHorde()) { View->Kills = Horde->GetKillCount(); }
	if (const APickupManager* Pickups = GameMode.GetPickups())
	{
		const FExpProgress& Progress = Pickups->GetProgress();
		const float Target = Progress.GetFraction();
		// Glir oppover, men hopper til null ved nytt nivaa.
		View->Exp = Target < View->Exp ? Target : FMath::Lerp(View->Exp, Target, 1.f - FMath::Exp(-14.f * DeltaSeconds));
		View->Level = Progress.GetLevel();
		View->ExpLeft = FExpProgress::ToNext(Progress.GetLevel()) - Progress.GetExp();
		View->LevelFlash = FMath::Clamp(1.f - Pickups->GetTimeSinceLevelUp() / 0.8f, 0.f, 1.f);
	}
}

void AHordeHUD::ReadCalm(const AHordeGameMode& GameMode, const AIldriPawn& Ildri, float DeltaSeconds)
{
	NearAge += DeltaSeconds;
	if (NearAge >= HordeHUDPriv::NearSeconds)
	{
		NearAge = 0.f;
		const AHordeManager* Horde = GameMode.GetHorde();
		bEnemyNear = Horde && Horde->GetSim().FindNearest(FVector2f(FVector2D(Ildri.GetActorLocation())), FRundeRo::Range) != INDEX_NONE;
	}
	const bool bFight = bEnemyNear || View->Boss.Shown > 0.f || View->Low > 0.f || HurtFlash > 0.05f || View->HealedShown > 0.f || View->LevelFlash > 0.f;
	Quiet.Update(bFight, URundeLagLagring::Get().IsOn(ERundedel::QuietHud), DeltaSeconds);
	View->Awake = Quiet.GetShown();
}

void AHordeHUD::ReadHits(const AIldriPawn& Ildri, float RunTime)
{
	View->Marks.Reset();
	View->LostShown = 0.f;
	const FVector Place = Ildri.GetActorLocation();
	const FVector Middle = Project(Place);
	if (Middle.Z <= 0.0 || ScreenW < 1.f || ScreenH < 1.f) { return; }
	View->Player = FVector2f(static_cast<float>(Middle.X) / ScreenW, static_cast<float>(Middle.Y) / ScreenH);
	for (const FRundeTreff& Hit : Ildri.GetHits().GetHits())
	{
		const float Shown = RundeFare::GetMark(RunTime - Hit.Time);
		if (Shown <= 0.f) { continue; }
		View->Lost = Hit.GetDamage();
		View->LostShown = Shown;
		// En meter mot den som traff, sett paa skjermen. Den kan alt vaere bak kameraet.
		const FVector Toward = (FVector(Hit.From.X, Hit.From.Y, Place.Z) - Place).GetSafeNormal2D();
		if (Toward.IsNearlyZero()) { continue; }
		const FVector Side = Project(Place + Toward * 100.0) - Middle;
		FRundeMerke& Mark = View->Marks.AddDefaulted_GetRef();
		Mark.Angle = RundeFare::GetAngle(FVector2f(static_cast<float>(Side.X), static_cast<float>(Side.Y)));
		Mark.Shown = Shown;
		Mark.Weight = FMath::Clamp(4.f * (Hit.Before - Hit.After) / View->MaxHealth, 0.f, 1.f);
	}
}

void AHordeHUD::ReadNumbers(const AHordeGameMode& GameMode)
{
	View->Numbers.Reset();
	const AHordeManager* Horde = GameMode.GetHorde();
	if (!Horde || ScreenW < 1.f || ScreenH < 1.f) { return; }
	for (const FSkadetall& Number : Horde->GetNumbers())
	{
		const FVector Place = Project(FVector(Number.Position.X, Number.Position.Y, Number.Height));
		if (Place.Z <= 0.0 || Place.X < 0.0 || Place.Y < 0.0 || Place.X > ScreenW || Place.Y > ScreenH) { continue; }
		FRundeTall& Shown = View->Numbers.AddDefaulted_GetRef();
		Shown.Place = FVector2f(static_cast<float>(Place.X) / ScreenW, static_cast<float>(Place.Y) / ScreenH);
		Shown.Amount = Number.Amount;
		Shown.Sort = Number.Sort;
		Shown.Shown = Number.GetShown();
		Shown.Side = Number.Side;
		Shown.Rise = Number.Age / FSkadetallListe::Life;
	}
}

void AHordeHUD::ReadArrows(const AHordeGameMode& GameMode, const AIldriPawn& Ildri)
{
	View->Arrows.Reset();
	const AHordeManager* Horde = GameMode.GetHorde();
	const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
	EHordeKind Kind = EHordeKind::Count;
	FVector2f Place(0.f, 0.f);
	if (Bosses && Bosses->GetBossPlace(Kind, Place))
	{
		// Navnet er alt lest av ReadBoss.
		AddArrow(Ildri.GetActorLocation(), Place, Kind == EHordeKind::Bellwether ? TEXT("Bell") : TEXT("Lantern"), FLinearColor(FColor(0xC7, 0x9B, 0xFF)), View->Boss.Name);
	}
	FString SecondName;
	float SecondHealth = 0.f;
	const ABossManager* Second = Bosses ? Bosses->GetSecond() : nullptr;
	if (Second && Second->GetBossPlace(Kind, Place) && Second->GetBossBar(SecondName, SecondHealth))
	{
		AddArrow(Ildri.GetActorLocation(), Place, Kind == EHordeKind::Bellwether ? TEXT("Bell") : TEXT("Lantern"), FLinearColor(FColor(0xC7, 0x9B, 0xFF)), SecondName);
	}
	const FStorySim* Story = GameMode.GetStory();
	if (Story && !Story->IsCleared() && Story->GetPlaces().IsValidIndex(Story->GetNextPlace()))
	{
		const FStoryRun* Run = Story->GetRun();
		AddArrow(Ildri.GetActorLocation(), Story->GetPlaces()[Story->GetNextPlace()].Position, Run->Kind == EStoryGoal::Reach ? TEXT("Bell") : TEXT("Flag"), MenyStil::Gold(), Run->Name);
	}
	// Bare den naermeste kisten. De andre faar pil naar den er aapnet.
	const AChestManager* Chests = Horde ? Horde->GetChests() : nullptr;
	const FVector2f Player(static_cast<float>(Ildri.GetActorLocation().X), static_cast<float>(Ildri.GetActorLocation().Y));
	const FHordeChest* Nearest = nullptr;
	if (Chests)
	{
		for (const FHordeChest& Chest : Chests->GetChests())
		{
			if (!Nearest || FVector2f::DistSquared(Chest.Position, Player) < FVector2f::DistSquared(Nearest->Position, Player)) { Nearest = &Chest; }
		}
	}
	if (Nearest) { AddArrow(Ildri.GetActorLocation(), Nearest->Position, TEXT("Chest"), MenyStil::Gold(), GameText::BossChest); }
}

void AHordeHUD::AddArrow(const FVector& From, const FVector2f& Target, FName Icon, const FLinearColor& Tint, const FString& Name)
{
	if (ScreenW < 1.f || ScreenH < 1.f) { return; }
	const FVector Goal(Target.X, Target.Y, From.Z);
	const FVector Seen = Project(Goal);
	if (Seen.Z > 0.0 && RundePil::IsSeen(FVector2f(static_cast<float>(Seen.X) / ScreenW, static_cast<float>(Seen.Y) / ScreenH))) { return; }
	// Retningen leses rett ved spilleren, for maalet kan vaere bak kameraet.
	const FVector Middle = Project(From);
	const FVector Side = Project(From + (Goal - From).GetSafeNormal2D() * 100.0) - Middle;
	const FVector2f Direction = FVector2f(static_cast<float>(Side.X), static_cast<float>(Side.Y)).GetSafeNormal();
	if (Middle.Z <= 0.0 || Direction.IsNearlyZero()) { return; }
	FRundePil& Arrow = View->Arrows.AddDefaulted_GetRef();
	Arrow.Icon = Icon;
	Arrow.Tint = Tint;
	Arrow.Name = Name;
	Arrow.Meters = FMath::Max(1, FMath::RoundToInt32(FVector::Dist2D(From, Goal) / 100.0));
	Arrow.Direction = Direction;
}

void AHordeHUD::ReadPowerups(const AHordeGameMode& GameMode)
{
	const UHordeUpgrades* Upgrades = GameMode.GetUpgrades();
	const int32 Taken = Upgrades ? Upgrades->GetTotalTaken() : 0;
	if (Taken == PowerupsTaken) { return; }
	PowerupsTaken = Taken;
	View->Powerups = RundeResultat::GetPowerups(Upgrades, View->Element);
}

void AHordeHUD::ReadBoss(const AHordeGameMode& GameMode, float DeltaSeconds)
{
	const AHordeManager* Horde = GameMode.GetHorde();
	const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
	FRundeBoss Next;
	const bool bWaiting = Bosses && Bosses->GetNextBoss(Next.Name, Next.Time);
	View->Timeline.Update(View->RunTime, bWaiting ? MakeArrayView(&Next, 1) : TConstArrayView<FRundeBoss>());

	FRundeBosslinje& Boss = View->Boss;
	float Health = 0.f;
	if (!Bosses || !Bosses->GetBossBar(Boss.Name, Health))
	{
		Boss.Hide();
		return;
	}
	Boss.Update(Health, ABossManager::GetPhaseMarks(), DeltaSeconds);
	FVector Place = FVector::ZeroVector;
	Boss.AttackShown = Bosses->GetAttackNotice(Boss.Attack, Boss.AttackIcon, Place);
	if (Boss.AttackShown <= 0.f) { return; }
	const FVector Seen = Project(Place);
	// Bak kameraet: midt paa hoeyre side.
	Boss.AttackPlace = Seen.Z > 0.0 ? FVector2f(static_cast<float>(Seen.X) / ScreenW, static_cast<float>(Seen.Y) / ScreenH) : FVector2f(0.75f, 0.5f);
}

void AHordeHUD::DrawLevelUp(const AHordeGameMode& GameMode)
{
	using namespace HordeHUDPriv;
	const APickupManager* Pickups = GameMode.GetPickups();
	if (!Pickups) { return; }
	const float Since = Pickups->GetTimeSinceLevelUp();
	const AHordeManager* Horde = GameMode.GetHorde();
	const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
	// Ankomsten til en boss fyller hele skjermen.
	const float Calm = Bosses ? 1.f - Bosses->GetMoments().GetTakeover() : 1.f;
	const float Shout = FMath::Clamp((1.6f - Since) / 0.4f, 0.f, 1.f) * Calm;
	if (Shout <= 0.f) { return; }
	const float Pop = 1.f + 0.35f * FMath::Exp(-Since * 9.f);
	// Lavere og mindre under en bosskamp, saa den ikke dekker bossen og navnet paa angrepet, og mens varselet om bossen staar der.
	FString Warning;
	const bool bLow = bHeadline || View->Boss.Shown > 0.f || (Bosses && Bosses->GetAnnouncement(Warning) > 0.f);
	PutText(GameText::LevelUp(Pickups->GetProgress().GetLevel()), ScreenW * 0.5f, ScreenH * (bLow ? 0.66f : 0.27f), (bLow ? 34.f : 52.f) * Pop, Tinted(Hordespill::Yellow, Shout), true, true);
}

void AHordeHUD::DrawWarning(const AHordeGameMode& GameMode)
{
	using namespace HordeHUDPriv;
	const AHordeManager* Horde = GameMode.GetHorde();
	const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
	FString Warning;
	const float Strength = Bosses ? Bosses->GetAnnouncement(Warning) : 0.f;
	if (Strength <= 0.f) { return; }
	// Varselet gjelder til bossen er her. Da tar ankomsten over.
	FString BossName;
	float BossHealth = 0.f;
	if (Bosses->GetBossBar(BossName, BossHealth) || Bosses->GetMoments().IsArriving()) { return; }
	const float Pulse = 0.85f + 0.15f * FMath::Sin(static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds(), 1000.0)) * 7.f);
	const float Y = ScreenH * 0.21f;
	PutText(Warning, ScreenW * 0.5f, Y, 46.f, Tinted(Hordespill::Orange, Strength * Pulse), true, true);
	const float Line = 460.f * Unit * Strength;
	DrawRect(Tinted(Hordespill::Gold, Strength), (ScreenW - Line) * 0.5f, Y + 38.f * Unit, Line, FMath::Max(1.f, 3.f * Unit));
}

void AHordeHUD::CountFps()
{
	// Snitt over et halvt sekund, saa tallet er lesbart.
	FpsSeconds += static_cast<float>(FApp::GetDeltaTime());
	++FpsFrames;
	if (FpsSeconds < 0.5f) { return; }
	View->Fps = FMath::RoundToInt32(FpsFrames / FpsSeconds);
	FpsSeconds = 0.f;
	FpsFrames = 0;
}

void AHordeHUD::DrawHint(float RunTime)
{
	using namespace HordeHUDPriv;
	const float Alpha = FMath::Clamp(HintSeconds - RunTime, 0.f, 1.f);
	if (Alpha <= 0.f) { return; }
	const FMenyTaster& Keys = UInnstillingLagring::GetCurrentKeys();
	PutText(GameText::MoveHint(Keys.GetMoveNames()),
		ScreenW * 0.5f, ScreenH - 282.f * Unit, 18.f, Tinted(Hordespill::Cream, Alpha), true, true);
	PutText(GameText::KeyHint(Keys.GetName(EMenytast::Restart, false), Keys.GetName(EMenytast::Pause, false)),
		ScreenW * 0.5f, ScreenH - 248.f * Unit, 14.f, Tinted(Hordespill::Yellow, Alpha), true, false);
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
	PutText(RundeTekst::Clock(GameMode.GetRunTime()), CentreX - ColumnOffset, CentreY + 32.f * Unit, 36.f, Tinted(Hordespill::Cream, Details), true, true);
	PutText(GameText::Kills, CentreX + ColumnOffset, CentreY - 14.f * Unit, 18.f, Tinted(Hordespill::Gold, Details), true, false);
	PutText(FString::FromInt(Kills), CentreX + ColumnOffset, CentreY + 32.f * Unit, 36.f, Tinted(Hordespill::Cream, Details), true, true);

	const float Pulse = 0.8f + 0.2f * FMath::Sin(DeathTime * 4.f);
	PutText(GameText::PressRestart(UInnstillingLagring::GetCurrentKeys().GetName(EMenytast::Restart, false)), CentreX, CentreY + 130.f * Unit, 24.f, Tinted(Hordespill::Yellow, Details * Pulse), true, true);
}
