#include "RundeLagSystem.h"

#include "../../BossManager.h"
#include "../../ChestManager.h"
#include "../../HordeGameMode.h"
#include "../../HordeManager.h"
#include "../../IldriPawn.h"
#include "../../PickupManager.h"
#include "../InnstillingLagring.h"
#include "../MenyActor.h"
#include "../MenyFigurer.h"
#include "../RundeTreff.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "RundeLagLagring.h"
#include "LagTegning.h"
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

void URundeLagSystem::SetUp()
{
	View = MakeShared<FRundeLagVisning>();
	if (!FApp::CanEverRender()) { return; }
	White = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));
	RundeLagSystemPriv::SetImage(View->White, White);
}

void URundeLagSystem::StartRun()
{
	Pickups.Reset();
	Pull.Reset();
	Voice.Reset();
	LastLevel = 1;
	LastExp = 0;
	LastHealth = -1.f;
	LastChests = 0;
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
	if (!View) { SetUp(); }
	const float Real = static_cast<float>(FMath::Min(FApp::GetDeltaTime(), 0.1));
	TickCountdown(*GameMode, Real);

	const AMenyActor* Menu = GameMode->GetMenu();
	const ABossManager* Bosses = GameMode->GetHorde() ? GameMode->GetHorde()->GetBosses() : nullptr;
	const bool bHidden = (Menu && Menu->IsHidingMeters()) || GameMode->IsRunOver() || (Bosses && Bosses->GetMoments().IsTakingOver());
	// Ankomsten fyller hele skjermen. Replikken til bossen kommer rett etterpaa.
	View->Quiet = Bosses ? 1.f - Bosses->GetMoments().GetTakeover() : 1.f;
	const float RunTime = GameMode->GetRunTime();
	const float Passed = RunTime - LastRunTime;
	if (Passed < 0.f) { StartRun(); }
	LastRunTime = RunTime;
	const AHordeManager* Horde = GameMode->GetHorde();
	Streak.Update(RunTime, Horde ? Horde->GetKillCount() : 0);
	// Staar runden stille, staar alt annet ogsaa stille.
	if (Passed == 0.f || bHidden) { return; }

	const URundeLagLagring& Wanted = URundeLagLagring::Get();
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
	const bool bWanted = Menu && !AMenyActor::IsPhotographing() && URundeLagLagring::Get().IsOn(ERundedel::Countdown);
	const bool bBefore = Countdown.IsRunning();
	// Uten fokus staar runden stille uansett. Da venter tallene ogsaa.
	const float Step = UInnstillingLagring::IsAway() ? 0.f : DeltaSeconds;
	Countdown.Update(Step, bWanted, Menu && Menu->IsPaused(), Menu && Menu->GetFlow().GetRoot() == EMenyside::Paused, Menu && !Menu->IsBeforeRun() && !GameMode.IsRunOver(), GameMode.GetRunTime());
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
		const bool bWanted = URundeLagLagring::Get().IsOn(ERundedel::BigPull);
		Pull.Update(DeltaSeconds, Gained, FExpProgress::ToNext(Now.GetLevel()), Items->IsPullingAll());
		View->Pull = Pull.GetNumber();
		View->PullShown = bWanted ? Pull.GetShown() : 0.f;
		View->PullPop = Pull.GetPop();
		View->PullSize = Pull.GetSize();
		// Det store tallet sier det samme som raden.
		if (Gained > 0 && View->PullShown <= 0.f) { Pickups.Add(EPlukk::Exp, Gained); }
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
	const AHordeManager* Horde = GameMode.GetHorde();
	const AChestManager* Chests = Horde ? Horde->GetChests() : nullptr;
	const int32 Left = Chests ? Chests->GetChests().Num() : 0;
	// En kiste forsvinner bare naar den blir aapnet.
	if (Left < LastChests) { Pickups.Add(EPlukk::Chest, 0); }
	LastChests = Left;
	Pickups.Step(DeltaSeconds);
	View->Rows.Reset();
	if (URundeLagLagring::Get().IsOn(ERundedel::PickupFeed)) { View->Rows.Append(Pickups.GetRows()); }
}

void URundeLagSystem::ReadMap(const AHordeGameMode& GameMode, float DeltaSeconds)
{
	const AHordeManager* Horde = GameMode.GetHorde();
	View->bMap = Horde && White && URundeLagLagring::Get().IsOn(ERundedel::Minimap);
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
	for (const ABossManager* Boss : { Bosses, Bosses ? Bosses->GetSecond() : nullptr })
	{
		if (!Boss || !Boss->GetBossPlace(Kind, Place)) { continue; }
		FKartmerke& Mark = View->Marks.AddDefaulted_GetRef();
		Mark.Icon = Kind == EHordeKind::Bellwether ? TEXT("Bell") : TEXT("Lantern");
		Mark.Tint = FLinearColor(FColor(0xC7, 0x9B, 0xFF));
		Mark.Place = View->Map.GetPlace(Place);
	}
	if (const APickupManager* Items = GameMode.GetPickups(); Items && Items->GetLodestone(Place))
	{
		FKartmerke& Mark = View->Marks.AddDefaulted_GetRef();
		Mark.Icon = TEXT("Lodestone");
		Mark.Tint = FLinearColor(FColor(0xFF, 0x7A, 0x88));
		Mark.Place = View->Map.GetPlace(Place);
	}
	if (const AChestManager* Chests = Horde->GetChests())
	{
		for (const FHordeChest& Chest : Chests->GetChests())
		{
			FKartmerke& Mark = View->Marks.AddDefaulted_GetRef();
			Mark.Icon = TEXT("Chest");
			Mark.Tint = FLinearColor(FColor(0xF2, 0xD0, 0x8A));
			Mark.Place = View->Map.GetPlace(Chest.Position);
		}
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
	View->LineShown = URundeLagLagring::Get().IsOn(ERundedel::Callouts) ? Voice.GetShown(RunTime) : 0.f;
}
