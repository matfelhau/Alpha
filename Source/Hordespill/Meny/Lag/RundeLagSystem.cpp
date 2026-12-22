#include "RundeLagSystem.h"

#include "../../BossManager.h"
#include "../../HordeGameMode.h"
#include "../../HordeManager.h"
#include "../../IldriPawn.h"
#include "../../PickupManager.h"
#include "../MenyActor.h"
#include "../MenyFigurer.h"
#include "../RundeTreff.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "RundeLagValg.h"
#include "SRundeLag.h"
#include "Stats/Stats.h"

namespace RundeLagSystemPriv
{
	/** Kartet leses saa ofte. Horden flytter seg lite imellom. */
	constexpr float MapSeconds = 0.1f;

	void SetImage(FSlateBrush& Brush, UTexture2D* Image)
	{
		Brush.SetResourceObject(Image);
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.ImageSize = FVector2D(64.0, 64.0);
	}
}

URundeLagSystem* URundeLagSystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<URundeLagSystem>() : nullptr;
}

bool URundeLagSystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId URundeLagSystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(URundeLagSystem, STATGROUP_Tickables);
}

void URundeLagSystem::Deinitialize()
{
	if (Widget && GEngine && GEngine->GameViewport) { GEngine->GameViewport->RemoveViewportWidgetContent(Widget.ToSharedRef()); }
	Widget.Reset();
	Super::Deinitialize();
}

void URundeLagSystem::SetUp()
{
	bReady = true;
	const TSharedRef<FRundeLagVisning> NewView = MakeShared<FRundeLagVisning>();
	View = NewView;
	if (!FApp::CanEverRender() || !GEngine || !GEngine->GameViewport) { return; }
	White = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
	RundeLagSystemPriv::SetImage(View->White, White);
	SAssignNew(Widget, SRundeLag, NewView);
	// Rett over SRundeHud, og under menyene.
	GEngine->GameViewport->AddViewportWidgetContent(Widget.ToSharedRef(), 11);
}

void URundeLagSystem::StartRun()
{
	Pickups.Reset();
	Voice.Reset();
	LastLevel = 1;
	LastExp = 0;
	LastHealth = -1.f;
	Healed = 0.f;
	MapAge = 1000.f;
	bBossWarned = false;
	bBossAlive = false;
	bWasLow = false;
}

void URundeLagSystem::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AIldriPawn* Player = GameMode ? GameMode->GetIldri() : nullptr;
	if (!Player) { return; }
	if (!bReady) { SetUp(); }
	const float Real = static_cast<float>(FMath::Min(FApp::GetDeltaTime(), 0.1));
	TickCountdown(*GameMode, Real);

	const AMenyActor* Menu = GameMode->GetMenu();
	const ABossManager* Bosses = GameMode->GetHorde() ? GameMode->GetHorde()->GetBosses() : nullptr;
	const bool bHidden = (Menu && Menu->IsHidingMeters()) || GameMode->IsRunOver() || (Bosses && Bosses->GetMoments().IsArriving());
	View->Shown = bHidden ? FMath::Max(0.f, View->Shown - 6.f * Real) : FMath::Min(1.f, View->Shown + 6.f * Real);
	const float RunTime = GameMode->GetRunTime();
	const float Passed = RunTime - LastRunTime;
	if (Passed < 0.f) { StartRun(); }
	LastRunTime = RunTime;
	const AHordeManager* Horde = GameMode->GetHorde();
	Streak.Update(RunTime, Horde ? Horde->GetKillCount() : 0);
	// Staar runden stille, staar alt annet ogsaa stille.
	if (Passed == 0.f || bHidden) { return; }

	const URundeLagValg& Wanted = URundeLagValg::Get();
	const float Step = FMath::Max(0.f, Passed);
	View->Element = Player->GetElement();
	View->Streak = Streak.GetShownCount();
	View->StreakShown = Wanted.IsOn(ERundedel::KillStreak) ? Streak.GetShown() : 0.f;
	View->StreakLeft = Streak.GetLeft();
	View->StreakPop = Streak.GetPop();
	ReadPickups(*GameMode, Step);
	ReadMap(*GameMode, Step);
	ReadLine(*GameMode);
}

void URundeLagSystem::TickCountdown(const AHordeGameMode& GameMode, float DeltaSeconds)
{
	const AMenyActor* Menu = GameMode.GetMenu();
	// Automatiske kjoeringer og menybildene skal gaa uten stopp.
	const bool bWanted = Menu && !AMenyActor::IsPhotographing() && URundeLagValg::Get().IsOn(ERundedel::Countdown);
	const bool bBefore = Countdown.IsRunning();
	// Uten fokus staar runden stille uansett. Da venter tallene ogsaa.
	const float Step = FApp::HasFocus() ? DeltaSeconds : 0.f;
	Countdown.Update(Step, bWanted, Menu && Menu->IsPaused(), Menu && !Menu->IsBeforeRun() && !GameMode.IsRunOver(), GameMode.GetRunTime());
	View->Countdown = Countdown.GetNumber();
	View->CountdownLeft = Countdown.GetFraction();
	if (Countdown.IsRunning() != bBefore && !(Menu && Menu->IsPaused())) { UGameplayStatics::SetGamePaused(this, Countdown.IsRunning()); }
}

void URundeLagSystem::ReadPickups(const AHordeGameMode& GameMode, float DeltaSeconds)
{
	if (const APickupManager* Items = GameMode.GetPickups())
	{
		const FExpProgress& Now = Items->GetProgress();
		int32 Gained = Now.GetExp() - LastExp;
		for (int32 Level = LastLevel; Level < Now.GetLevel(); ++Level) { Gained += FExpProgress::ToNext(Level); }
		LastLevel = Now.GetLevel();
		LastExp = Now.GetExp();
		if (Gained > 0) { Pickups.Add(EPlukk::Exp, Gained); }
	}
	const float Health = GameMode.GetIldri()->GetHealth();
	if (LastHealth >= 0.f && Health > LastHealth) { Healed += Health - LastHealth; }
	LastHealth = Health;
	const int32 Whole = FMath::FloorToInt(Healed);
	if (Whole > 0)
	{
		Healed -= Whole;
		Pickups.Add(EPlukk::Health, Whole);
	}
	Pickups.Step(DeltaSeconds);
	View->Rows.Reset();
	if (URundeLagValg::Get().IsOn(ERundedel::PickupFeed)) { View->Rows.Append(Pickups.GetRows()); }
}

void URundeLagSystem::ReadMap(const AHordeGameMode& GameMode, float DeltaSeconds)
{
	const AHordeManager* Horde = GameMode.GetHorde();
	View->bMap = Horde && White && URundeLagValg::Get().IsOn(ERundedel::Minimap);
	MapAge += DeltaSeconds;
	if (!View->bMap || MapAge < RundeLagSystemPriv::MapSeconds) { return; }
	MapAge = 0.f;
	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	const APlayerCameraManager* Camera = Controller ? Controller->PlayerCameraManager.Get() : nullptr;
	const float Yaw = Camera ? FMath::DegreesToRadians(static_cast<float>(Camera->GetCameraRotation().Yaw)) : 0.f;
	View->Map.Begin(FVector2f(FVector2D(GameMode.GetIldri()->GetActorLocation())), Yaw);
	Horde->GetSim().VisitCrowd([this](const FVector2f& Where, int32 Count) { View->Map.Add(Where, Count); });

	View->Marks.Reset();
	EHordeKind Kind = EHordeKind::Count;
	FVector2f Place(0.f, 0.f);
	const ABossManager* Bosses = Horde->GetBosses();
	if (Bosses && Bosses->GetBossPlace(Kind, Place))
	{
		FKartmerke& Mark = View->Marks.AddDefaulted_GetRef();
		Mark.Icon = Kind == EHordeKind::Bellwether ? TEXT("Bell") : TEXT("Lantern");
		Mark.Tint = FLinearColor(FColor(0xC7, 0x9B, 0xFF));
		Mark.Place = View->Map.GetPlace(Place);
	}
}

void URundeLagSystem::ReadLine(const AHordeGameMode& GameMode)
{
	const float RunTime = GameMode.GetRunTime();
	const AIldriPawn& Player = *GameMode.GetIldri();
	const AHordeManager* Horde = GameMode.GetHorde();
	const ABossManager* Bosses = Horde ? Horde->GetBosses() : nullptr;
	FString Ignored;
	EHordeKind Kind = EHordeKind::Count;
	FVector2f Place(0.f, 0.f);
	const bool bWarned = Bosses && Bosses->GetAnnouncement(Ignored) > 0.f;
	const bool bAlive = Bosses && Bosses->GetBossPlace(Kind, Place);
	const bool bLow = RundeFare::GetDanger(Player.GetHealth(), Player.GetMaxHealth()) > 0.f;

	bool bNew = false;
	if (bWarned && !bBossWarned) { bNew = Voice.Ask(EReplikk::BossComes, RunTime); }
	else if (bLow && !bWasLow) { bNew = Voice.Ask(EReplikk::LowHealth, RunTime); }
	else if (!bAlive && bBossAlive) { bNew = Voice.Ask(EReplikk::BossFalls, RunTime); }
	bBossWarned = bWarned;
	bBossAlive = bAlive;
	bWasLow = bLow;

	if (bNew)
	{
		const FMenyFigur& Figure = MenyFigurer::All()[MenyFigurer::GetSelected(this)];
		View->Speaker = Figure.Name;
		View->Line = RundeReplikker::Get(*Figure.Id.ToString(), Voice.GetEvent(), Voice.GetTurn());
		if (PortraitOf != Figure.Id)
		{
			PortraitOf = Figure.Id;
			const FString File = FPaths::ProjectContentDir() / TEXT("Meny/Portrett") / Figure.Id.ToString() + TEXT(".png");
			Portrait = FPaths::FileExists(File) ? FImageUtils::ImportFileAsTexture2D(File) : nullptr;
			View->bPortrait = Portrait != nullptr;
			if (Portrait) { RundeLagSystemPriv::SetImage(View->Portrait, Portrait); }
		}
	}
	View->LineShown = URundeLagValg::Get().IsOn(ERundedel::Callouts) ? Voice.GetShown(RunTime) : 0.f;
}
