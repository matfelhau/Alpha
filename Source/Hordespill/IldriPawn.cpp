#include "IldriPawn.h"

#include "AbilityManager.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "Evner/TeamManager.h"
#include "HordeGameMode.h"
#include "HordeRoster.h"
#include "HordeManager.h"
#include "HordespillTypes.h"
#include "IldriFigure.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Meny/MenyActor.h"
#include "Meny/InnstillingLagring.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace IldriPawnPriv
{
	constexpr float HalfHeight = 90.f;

	constexpr float AccelerationTime = 0.05f;
	constexpr float TurnSharpness = 20.f;
	constexpr float CastFacingHold = 0.22f;
	constexpr float SweepFacingHold = 0.4f;
	/** Mer enn dette kan ikke overkroppen vris i forhold til beina. */
	constexpr float MaxTwist = 80.f;
	constexpr float HitProtectionTime = 0.5f;
	constexpr float RestartDelay = 0.4f;

	constexpr float CameraPitch = -45.f;
	constexpr float CameraDistance = 2150.f;
	/** Ved det siste treffet paa en boss. Bossen er opptil fire meter hoey. */
	constexpr float CloseUpDistance = 1050.f;
	constexpr float CloseUpHeight = 150.f;
	constexpr float CameraFov = 50.f;
	constexpr float CameraSharpness = 10.f;
	constexpr float ShakeAmplitude = 16.f;

	constexpr float TailLength = 17.f;
	constexpr float CapeLength = 26.f;

	enum EPaint : int32
	{
		Red, Orange, Yellow, Cream, Navy, Gold, Skin, FlameOuter, FlameInner, LanternGlass, PaintCount
	};

	struct FPaintInfo
	{
		FColor Color;
		float Glow;
	};

	FPaintInfo GetPaint(int32 Index)
	{
		switch (Index)
		{
		case Red: return { Hordespill::Red, 0.f };
		case Orange: return { Hordespill::Orange, 0.f };
		case Yellow: return { Hordespill::Yellow, 0.f };
		case Cream: return { Hordespill::Cream, 0.f };
		case Navy: return { Hordespill::Navy, 0.f };
		case Gold: return { Hordespill::Gold, 0.f };
		case Skin: return { Hordespill::Skin, 0.f };
		case FlameOuter: return { Hordespill::Orange, 2.5f };
		case FlameInner: return { Hordespill::Yellow, 3.5f };
		default: return { Hordespill::Yellow, 1.5f };
		}
	}

	/** Andel av veien mot maalet paa DeltaSeconds, uavhengig av bildefrekvens. */
	float Approach(float Sharpness, float DeltaSeconds)
	{
		return 1.f - FMath::Exp(-Sharpness * DeltaSeconds);
	}
}

AIldriPawn::AIldriPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(Hordespill::PlayerRadius, IldriPawnPriv::HalfHeight);
	Capsule->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Capsule->SetGenerateOverlapEvents(false);
	SetRootComponent(Capsule);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Capsule);
	Camera->SetUsingAbsoluteLocation(true);
	Camera->SetUsingAbsoluteRotation(true);
	Camera->bUsePawnControlRotation = false;
	Camera->SetFieldOfView(IldriPawnPriv::CameraFov);
	Camera->SetRelativeRotation(FRotator(IldriPawnPriv::CameraPitch, 0.f, 0.f));
	// Bevegelsesuskarphet gjoer horden grumsete naar kameraet foelger etter.
	Camera->PostProcessSettings.bOverride_MotionBlurAmount = true;
	Camera->PostProcessSettings.MotionBlurAmount = 0.f;
}

void AIldriPawn::BeginPlay()
{
	Super::BeginPlay();
	// -HordeNaer=700 flytter kameraet naermere, bare for aa se paa figuren.
	FParse::Value(FCommandLine::Get(), TEXT("HordeNaer="), NearCamera);
	FParse::Value(FCommandLine::Get(), TEXT("HordeVinkel="), NearPitch);
	FParse::Value(FCommandLine::Get(), TEXT("HordeRundt="), NearYaw);
	ResetForRun();
	// Et nytt element venter til runden starter. Aa bygge figuren paa nytt for det gir bare et rykk i menyen.
	if (UHordeSelection* Selection = UHordeSelection::Get(this)) { Selection->OnSelectionChanged.AddWeakLambda(this, [this](const FHordeCharacter&) { ShowChoice(); }); }
}

float AIldriPawn::GetMaxHealth() const
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	return Hordespill::PlayerMaxHealth * (GameMode ? GameMode->GetFactors().MaxHealth : 1.f);
}

void AIldriPawn::Heal(float Amount)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
<<<<<<< HEAD
	if (GameMode && !GameMode->GetChallenges().CanHeal()) { return; }
=======
	if (GameMode && GameMode->GetRush()) { return; }
>>>>>>> origin/claude/boss-rush
	if (IsAlive() && Amount > 0.f) { Health = FMath::Min(GetMaxHealth(), Health + Amount); }
}

void AIldriPawn::ShowSelected()
{
	const UHordeSelection* Selection = UHordeSelection::Get(this);
	if (!Selection) { return; }
	const FHordeCharacter& Character = Selection->GetSelected();
	const EHordeElement Chosen = Selection->GetElement(Character.Id);
	if (ShownId == Character.Id && Element == Chosen && (Figure || FigureRoot)) { return; }
	Element = Chosen;
	ShowCharacter(Character, FParse::Param(FCommandLine::Get(), TEXT("HordeEnkelFigur")));
}

void AIldriPawn::ShowCharacter(const FHordeCharacter& Character, bool bSimple)
{
	ShownId = Character.Id;
	ClearFigure();
	Figure = NewObject<UIldriFigure>(this);
	Figure->SetupAttachment(Capsule);
	Figure->SetRelativeLocation(FVector(0.0, 0.0, -IldriPawnPriv::HalfHeight));
	Figure->RegisterComponent();
	if (!bSimple && Figure->Build(Character))
	{
		// Tegneseriestilen med en gang. Landskapet merker nye deler bare to ganger i sekundet, og til da er hun moerk.
		ForEachComponent<UPrimitiveComponent>(false, [](UPrimitiveComponent* Part) { Part->SetRenderCustomDepth(true); });
		return;
	}
	ClearFigure();
	BuildFigure();
}

void AIldriPawn::ShowChoice()
{
	// En runde som er i gang, beholder figuren og elementet til neste start.
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AMenyActor* Menu = GameMode ? GameMode->GetMenu() : nullptr;
	if (GameMode && (!Menu || !Menu->IsBeforeRun())) { return; }
	ShowSelected();
	if (Figure) { Figure->SnapFigure(); }
	TickFigure(0.f);
	TickPaint();
}

void AIldriPawn::ClearFigure()
{
	// Kropp, haar, vaapen og ledd er egne komponenter og forsvinner ikke av seg selv.
	for (USceneComponent* Root : { static_cast<USceneComponent*>(Figure.Get()), FigureRoot.Get() })
	{
		if (!Root) { continue; }
		TArray<USceneComponent*> Parts;
		Root->GetChildrenComponents(true, Parts);
		for (USceneComponent* Part : Parts) { Part->DestroyComponent(); }
		Root->DestroyComponent();
	}
	Figure = nullptr;
	FigureRoot = BodyPivot = HeadPivot = LeftLeg = RightLeg = LeftArm = RightArm = FlamePivot = LanternPivot = nullptr;
	TailPivots.Reset();
	CapePivots.Reset();
	Paints.Reset();
}

void AIldriPawn::ResetForRun()
{
	Hits.Reset();
	ShowSelected();
	// Autopilot og usaarbarhet er testflagg og beholdes mellom runder.
	Health = GetMaxHealth();
	MoveVelocity = FVector::ZeroVector;
	AutoDirection = FVector::ZeroVector;
	FacingYaw = 180.f; // mot kameraet
	CastFacingTime = 0.f;
	HitProtection = 0.f;
	DashMove.Reset();
	TimeSinceDeath = 0.f;
	CastPose = 0.f;
	TimeSinceCast = TimeToCast = FIldriFigureState::NoCast;
	Sweep = -1;
	LanternHeat = 0.f;
	Drag = DragRate = Swing = SwingRate = 0.f;
	ShakeLevel = 0.f;
	SetActorLocationAndRotation(FVector(0.f, 0.f, IldriPawnPriv::HalfHeight), FRotator::ZeroRotator);
	if (Figure) { Figure->SnapFigure(); }
	TickFigure(0.f);
	TickPaint();
	TickCamera(0.f, true);
}

// --- Inndata ---

void AIldriPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Enhanced)
	{
		UE_LOG(LogTemp, Error, TEXT("Ildri: InputComponent er ikke UEnhancedInputComponent, sjekk DefaultInput.ini"));
		return;
	}

	if (!InputMapping)
	{
		InputMapping = NewObject<UInputMappingContext>(this, TEXT("IldriInput"));
		MoveAction = NewObject<UInputAction>(this, TEXT("IldriMove"));
		RestartAction = NewObject<UInputAction>(this, TEXT("IldriRestart"));
		ConfirmAction = NewObject<UInputAction>(this, TEXT("IldriConfirm"));
		QuitAction = NewObject<UInputAction>(this, TEXT("IldriQuit"));
		TrainingAction = NewObject<UInputAction>(this, TEXT("IldriTraining"));

		// X = hoeyre, Y = opp paa skjermen. Motsatte taster nuller hverandre ut.
		MoveAction->ValueType = EInputActionValueType::Axis2D;
		MoveAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;

		for (int32 Slot = 0; Slot < AAbilityManager::NumSlots; ++Slot) { AbilityActions.Add(NewObject<UInputAction>(this, *FString::Printf(TEXT("IldriAbility%d"), Slot))); }
		for (int32 Helper = 0; Helper < TeamRules::NumHelpers; ++Helper) { HelperActions.Add(NewObject<UInputAction>(this, *FString::Printf(TEXT("IldriHelper%d"), Helper))); }
		if (UInnstillingLagring* Settings = UInnstillingLagring::Get()) { Settings->OnKeysChanged.AddUObject(this, &AIldriPawn::MapKeys); }
	}
	MapKeys();

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
	{
		Subsystem->AddMappingContext(InputMapping, 0);
	}

	// Bevegelsen leses hver rute i ReadMoveInput.
	Enhanced->BindActionValue(MoveAction);
	Enhanced->BindAction(RestartAction, ETriggerEvent::Started, this, &AIldriPawn::OnRestartPressed);
	Enhanced->BindAction(ConfirmAction, ETriggerEvent::Started, this, &AIldriPawn::OnConfirmPressed);
	Enhanced->BindAction(QuitAction, ETriggerEvent::Started, this, &AIldriPawn::OnQuitPressed);
	Enhanced->BindAction(TrainingAction, ETriggerEvent::Started, this, &AIldriPawn::OnTrainingPressed);
	for (int32 Slot = 0; Slot < AbilityActions.Num(); ++Slot) { Enhanced->BindAction(AbilityActions[Slot].Get(), ETriggerEvent::Started, this, &AIldriPawn::OnAbilityPressed, Slot); }
	for (int32 Helper = 0; Helper < HelperActions.Num(); ++Helper) { Enhanced->BindAction(HelperActions[Helper].Get(), ETriggerEvent::Started, this, &AIldriPawn::OnHelperPressed, Helper); }
}

void AIldriPawn::MapKeys()
{
	const FMenyTaster& Keys = UInnstillingLagring::GetCurrentKeys();
	InputMapping->UnmapAll();
	auto MapMove = [this](const FKey& Key, bool bVertical, bool bNegative)
	{
		FEnhancedActionKeyMapping& Mapping = InputMapping->MapKey(MoveAction, Key);
		if (bNegative) { Mapping.Modifiers.Add(NewObject<UInputModifierNegate>(InputMapping.Get())); }
		if (bVertical) { Mapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(InputMapping.Get())); }
	};
	MapMove(Keys.Get(EMenytast::Up, false), true, false);
	MapMove(Keys.Get(EMenytast::Down, false), true, true);
	MapMove(Keys.Get(EMenytast::Right, false), false, false);
	MapMove(Keys.Get(EMenytast::Left, false), false, true);
	// Pilene gaar alltid, saa lenge de ikke er valgt til noe annet.
	if (!Keys.IsUsed(EKeys::Up)) { MapMove(EKeys::Up, true, false); }
	if (!Keys.IsUsed(EKeys::Down)) { MapMove(EKeys::Down, true, true); }
	if (!Keys.IsUsed(EKeys::Right)) { MapMove(EKeys::Right, false, false); }
	if (!Keys.IsUsed(EKeys::Left)) { MapMove(EKeys::Left, false, true); }
	FEnhancedActionKeyMapping& Stick = InputMapping->MapKey(MoveAction, EKeys::Gamepad_Left2D);
	Stick.Modifiers.Add(NewObject<UInputModifierDeadZone>(InputMapping.Get()));

	for (const bool bPad : { false, true })
	{
		InputMapping->MapKey(RestartAction, Keys.Get(EMenytast::Restart, bPad));
		InputMapping->MapKey(QuitAction, Keys.Get(EMenytast::Pause, bPad));
		InputMapping->MapKey(TrainingAction, Keys.Get(EMenytast::Training, bPad));
		for (int32 Helper = 0; Helper < HelperActions.Num(); ++Helper) { InputMapping->MapKey(HelperActions[Helper], Keys.Get(static_cast<EMenytast>(static_cast<int32>(EMenytast::Helper1) + Helper), bPad)); }
		for (int32 Slot = 0; Slot < AbilityActions.Num(); ++Slot) { InputMapping->MapKey(AbilityActions[Slot], Keys.Get(static_cast<EMenytast>(static_cast<int32>(EMenytast::Ability1) + Slot), bPad)); }
	}
	// Esc pauser alltid.
	if (Keys.Get(EMenytast::Pause, false) != EKeys::Escape) { InputMapping->MapKey(QuitAction, EKeys::Escape); }
	for (const FKey& Key : { EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom }) { InputMapping->MapKey(ConfirmAction, Key); }

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer)) { Subsystem->RequestRebuildControlMappings(); }
}

void AIldriPawn::OnRestartPressed()
{
	AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (!GameMode) { return; }
	if (GameMode->IsRunOver()) { TryRestartAfterDeath(); }
	else { GameMode->RestartRun(); }
}

void AIldriPawn::OnConfirmPressed()
{
	TryRestartAfterDeath();
}

void AIldriPawn::TryRestartAfterDeath()
{
	AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	// Litt ventetid, saa et tilfeldig trykk ikke hopper over doedsskjermen.
	if (GameMode && GameMode->IsRunOver() && TimeSinceDeath >= IldriPawnPriv::RestartDelay)
	{
		GameMode->RestartRun();
	}
}

void AIldriPawn::OnQuitPressed()
{
	if (AHordeGameMode* GameMode = AHordeGameMode::Get(this)) { GameMode->OpenPauseMenu(); }
}

void AIldriPawn::OnTrainingPressed()
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (GameMode && GameMode->GetTraining() && GameMode->GetMenu()) { GameMode->GetMenu()->OpenPage(TEXT("training")); }
}

void AIldriPawn::OnAbilityPressed(int32 Slot)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (AAbilityManager* Abilities = GameMode ? GameMode->GetAbilities() : nullptr) { Abilities->Press(Slot); }
}

void AIldriPawn::OnHelperPressed(int32 Helper)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (ATeamManager* Team = GameMode ? GameMode->GetTeam() : nullptr) { Team->Press(Helper); }
}

FVector AIldriPawn::ReadMoveInput() const
{
	const UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Enhanced || !MoveAction) { return FVector::ZeroVector; }
	const FVector2D Value = Enhanced->GetBoundActionValue(MoveAction).Get<FVector2D>();
	// Kameraet ser langs +X, saa opp paa skjermen er +X og hoeyre er +Y.
	return FVector(Value.Y, Value.X, 0.0).GetClampedToMaxSize2D(1.0);
}

FVector AIldriPawn::AutopilotInput(float DeltaSeconds)
{
	const FVector Location = GetActorLocation();
	const FVector Flat(Location.X, Location.Y, 0.0);
	const FVector Outward = Flat.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Tangent(-Outward.Y, Outward.X, 0.0);

	// Stor sirkel, trukket inn mot oensket radius.
	const double CircleRadius = Hordespill::ArenaHalfSize * 0.55;
	const double RadiusError = FMath::Clamp((CircleRadius - Flat.Size2D()) / 600.0, -1.5, 1.0);
	FVector Wish = Tangent + Outward * RadiusError;

	// Vik unna naermeste fiende, helst til siden vi allerede er paa vei.
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	// I naerkamp maa hun helt inntil, men ikke saa naer at de skader henne.
	const bool bMelee = UHordeSelection::HasAbility(this, TEXT("RadiantArc")) || UHordeSelection::HasAbility(this, TEXT("Reap")) || UHordeSelection::HasAbility(this, TEXT("FlareKick"));
	const bool bRings = UHordeSelection::HasAbility(this, TEXT("PowerChord")) || UHordeSelection::HasAbility(this, TEXT("PetalRing")) || UHordeSelection::HasAbility(this, TEXT("Drizzle")) || UHordeSelection::HasAbility(this, TEXT("Nightfall")) || UHordeSelection::HasAbility(this, TEXT("LongStroke"));
	const float AvoidRange = bMelee ? 280.f : bRings ? 380.f : 650.f;
	FVector EnemyLocation = FVector::ZeroVector;
	FVector EnemyVelocity = FVector::ZeroVector;
	const bool bNear = Horde && Horde->FindNearest(Location, AvoidRange, EnemyLocation, EnemyVelocity);
	if (bNear)
	{
		const FVector Away = (Location - EnemyLocation).GetSafeNormal2D(UE_SMALL_NUMBER, Tangent);
		FVector Side(-Away.Y, Away.X, 0.0);
		if (FVector::DotProduct(Side, Tangent) < 0.0) { Side = -Side; }
		const double Threat = 1.0 - FMath::Clamp(FVector::Dist2D(Location, EnemyLocation) / AvoidRange, 0.0, 1.0);
		Wish += (Away * 2.2 + Side * 1.2) * Threat;
	}
	else if ((bMelee || bRings) && Horde && Horde->FindNearest(Location, 1500.f, EnemyLocation, EnemyVelocity))
	{
		Wish += (EnemyLocation - Location).GetSafeNormal2D() * 2.0;
	}
	if (UHordeSelection::HasAbility(this, TEXT("Stillwater")) && GameMode && !bNear)
	{
		// Smaa runder, saa ringen av dammer blir sluttet. Er en fiende naer, gaar det aa vike foran.
		const double Turn = GameMode->GetRunTime() * UE_DOUBLE_TWO_PI / 5.0;
		Wish = Wish * 0.25 + FVector(FMath::Cos(Turn), FMath::Sin(Turn), 0.0) * 2.0;
	}
	const FStorySim* Story = GameMode ? GameMode->GetStory() : nullptr;
	const int32 Goal = Story ? Story->GetNextPlace() : INDEX_NONE;
	if (Goal != INDEX_NONE)
	{
		// Til neste sted i historien, og bli der. Sist, saa ingen evne leder henne bort.
		const FVector2f& Place = Story->GetPlaces()[Goal].Position;
		const FVector Way = FVector(Place.X, Place.Y, 0.0) - Flat;
		Wish = Wish * 0.4 + Way.GetSafeNormal2D() * (Story->IsInRing() ? Way.Size2D() / Story->GetRun()->Radius : 3.0);
	}
	AutoDirection = FMath::Lerp(AutoDirection, Wish.GetSafeNormal2D(), static_cast<double>(IldriPawnPriv::Approach(7.f, DeltaSeconds)));
	return AutoDirection.GetSafeNormal2D();
}

// --- Liv ---

bool AIldriPawn::TakeHit(float Damage, const FVector& From, EHordeKind Kind, bool bShot)
{
	if (Damage <= 0.f || bInvulnerable || !IsAlive() || HitProtection > 0.f || DashMove.IsRunning()) { return false; }

	AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (GameMode && GameMode->IsSafe()) { return false; }
	FRundeTreff Hit;
	Hit.Time = GameMode ? GameMode->GetRunTime() : 0.f;
	Hit.Before = Health;
	Health = FMath::Max(0.f, Health - Damage);
	Hit.After = Health;
	Hit.From = FVector2f(FVector2D(From));
	Hit.Kind = Kind;
	Hit.bShot = bShot;
	Hits.Add(Hit);
	HitProtection = IldriPawnPriv::HitProtectionTime;
	AddCameraKick(0.8f);
	if (GameMode)
	{
		GameMode->GetRunLog().AddHit();
		GameMode->GetCounter().AddHit(Kind, Hit.Before - Hit.After, bShot);
	}

	// Paa Training Ground reiser hun seg med en gang.
	if (!IsAlive() && GameMode && GameMode->GetTraining()) { Health = GetMaxHealth(); }
	// I historien reiser hun seg en gang i hver runde, og mister en stjerne.
	if (!IsAlive() && GameMode && GameMode->TryGetUp())
	{
		Health = GetMaxHealth() * StoryRules::GetUpHealth;
		HitProtection = StoryRules::GetUpSeconds;
		AddCameraKick(1.f);
	}
	if (!IsAlive())
	{
		TimeSinceDeath = 0.f;
		// Snu mot den som traff, saa hun velter bort fra den.
		const FVector ToEnemy = From - GetActorLocation();
		if (ToEnemy.SizeSquared2D() > 1.0) { FacingYaw = static_cast<float>(ToEnemy.Rotation().Yaw); }
		AddCameraKick(1.f);
		const AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
		Hits.SetSurrounded(Horde && Horde->IsSurrounding(GetActorLocation()));
		if (GameMode) { GameMode->NotifyPlayerDied(); }
	}
	return true;
}

FVector AIldriPawn::GetMuzzleLocation() const
{
	if (Figure) { return Figure->GetMuzzle(); }
	if (FlamePivot) { return FlamePivot->GetComponentLocation() + FVector(0.0, 0.0, 14.0); }
	return GetActorLocation() + FRotator(0.f, FacingYaw, 0.f).RotateVector(FVector(45.0, -35.0, 20.0));
}

void AIldriPawn::NotifyCast(const FVector& Direction)
{
	if (!IsAlive()) { return; }
	if (Direction.SizeSquared2D() > UE_KINDA_SMALL_NUMBER)
	{
		CastYaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X)));
		CastFacingTime = IldriPawnPriv::CastFacingHold;
	}
	CastPose = 1.f;
	++CastCount;
	TimeSinceCast = 0.f;
	LanternHeat = FMath::Min(1.f, LanternHeat + 0.3f);
}

void AIldriPawn::NotifySweep(const FVector& Direction, int32 Step, float Rate)
{
	if (!IsAlive()) { return; }
	NotifyCast(Direction);
	Sweep = Step;
	++SweepCount;
	SweepTime = 0.f;
	SweepRate = Rate;
	// Hun staar vendt mot maalet til sveipet er ferdig.
	CastFacingTime = IldriPawnPriv::SweepFacingHold / Rate;
}

double AIldriPawn::GetSweepHeight() const
{
	return Figure ? Figure->GetHandHeight() : GetActorLocation().Z;
}

void AIldriPawn::Dash(float Distance, float Time)
{
	if (!IsAlive()) { return; }
	const bool bMoving = MoveVelocity.SizeSquared2D() > FMath::Square(40.0);
	const FVector Way = bMoving ? MoveVelocity.GetSafeNormal2D() : FRotator(0.0, FacingYaw, 0.0).Vector();
	DashMove.Begin(FVector2f(FVector2D(Way)), Distance, Time);
}

void AIldriPawn::AddCameraKick(float Strength)
{
	const float Kick = FMath::Clamp(Strength, 0.f, 1.f);
	// Mange smaa spark samtidig faar aldri bli til ett stort.
	const float Ceiling = FMath::Min(1.f, Kick * 1.25f);
	if (ShakeLevel < Ceiling) { ShakeLevel = FMath::Min(Ceiling, ShakeLevel + Kick); }
}

// --- Oppdatering ---

void AIldriPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (DeltaSeconds <= 0.f) { return; }

	HitProtection = FMath::Max(0.f, HitProtection - DeltaSeconds);
	CastFacingTime = FMath::Max(0.f, CastFacingTime - DeltaSeconds);
	if (!IsAlive()) { TimeSinceDeath += DeltaSeconds; }

	TickMovement(DeltaSeconds);
	TickFacing(DeltaSeconds);
	TickFigure(DeltaSeconds);
	TickPaint();
	TickCamera(DeltaSeconds, false);
}

void AIldriPawn::TickMovement(float DeltaSeconds)
{
	FVector Input = FVector::ZeroVector;
	if (IsAlive()) { Input = bAutopilot ? AutopilotInput(DeltaSeconds) : ReadMoveInput(); }

	const FVector OldVelocity = MoveVelocity;
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const float Speed = Hordespill::PlayerSpeed * (GameMode ? GameMode->GetFactors().MoveSpeed : 1.f);
	MoveVelocity = FMath::VInterpConstantTo(OldVelocity, Input * Speed, DeltaSeconds, Speed / IldriPawnPriv::AccelerationTime);

	const FVector2f Rush = IsAlive() ? DashMove.Step(DeltaSeconds) : FVector2f(0.f, 0.f);
	FVector Location = GetActorLocation() + (OldVelocity + MoveVelocity) * (0.5 * DeltaSeconds) + FVector(Rush.X, Rush.Y, 0.0);
	const double Limit = Hordespill::ArenaHalfSize - Hordespill::PlayerRadius;
	if (FMath::Abs(Location.X) > Limit) { Location.X = FMath::Clamp(Location.X, -Limit, Limit); MoveVelocity.X = 0.0; }
	if (FMath::Abs(Location.Y) > Limit) { Location.Y = FMath::Clamp(Location.Y, -Limit, Limit); MoveVelocity.Y = 0.0; }
	Location.Z = IldriPawnPriv::HalfHeight;
	SetActorLocation(Location);
}

void AIldriPawn::TickFacing(float DeltaSeconds)
{
	if (!IsAlive()) { return; }
	float TargetYaw = FacingYaw;
	// Den menneskelige figuren loeper dit hun gaar; ellers ville beina gaatt feil vei.
	const bool bMoving = MoveVelocity.SizeSquared2D() > FMath::Square(40.0);
	if (CastFacingTime > 0.f && !(Figure && bMoving)) { TargetYaw = CastYaw; }
	else if (bMoving) { TargetYaw = static_cast<float>(MoveVelocity.Rotation().Yaw); }

	const float Step = FMath::FindDeltaAngleDegrees(FacingYaw, TargetYaw) * IldriPawnPriv::Approach(IldriPawnPriv::TurnSharpness, DeltaSeconds);
	FacingYaw = FRotator3f::NormalizeAxis(FacingYaw + Step);
	// Haar og kappe slenger etter i svingen.
	SwingRate -= Step * 5.f;
}

void AIldriPawn::TickFigure(float DeltaSeconds)
{
	if (Figure)
	{
		CastPose *= FMath::Exp(-9.f * DeltaSeconds);
		FIldriFigureState State;
		State.Velocity = MoveVelocity;
		State.FacingYaw = FacingYaw;
		State.Speed01 = FMath::Min(1.f, static_cast<float>(MoveVelocity.Size2D()) / Hordespill::PlayerSpeed);
		State.CastPose = CastPose;
		TimeSinceCast = FMath::Min(TimeSinceCast + DeltaSeconds, FIldriFigureState::NoCast);
		State.TimeSinceCast = TimeSinceCast;
		State.TimeToCast = TimeToCast;
		SweepTime = FMath::Min(SweepTime + DeltaSeconds * SweepRate, FIldriFigureState::NoCast);
		State.Sweep = Sweep;
		State.SweepCount = SweepCount;
		State.SweepTime = SweepTime;
		State.SweepTwist = CastFacingTime > 0.f ? FMath::Clamp(FMath::FindDeltaAngleDegrees(FacingYaw, CastYaw), -IldriPawnPriv::MaxTwist, IldriPawnPriv::MaxTwist) : 0.f;
		State.Flash = GetHitFlash();
		State.TimeSinceDeath = TimeSinceDeath;
		FlameLit = FMath::FInterpConstantTo(FlameLit, bFlameWanted ? 1.f : 0.f, DeltaSeconds, 1.6f);
		State.FlameLit = FlameLit;
		State.bLively = bLively;
		State.bAlive = IsAlive();
		Figure->UpdateFigure(State, DeltaSeconds);
		return;
	}
	if (!FigureRoot) { return; }
	const bool bAlive = IsAlive();

	AnimTime += DeltaSeconds;
	const FVector LocalVelocity = FRotator(0.f, FacingYaw, 0.f).UnrotateVector(MoveVelocity) / Hordespill::PlayerSpeed;
	const float Forward = static_cast<float>(LocalVelocity.X);
	const float Sideways = static_cast<float>(LocalVelocity.Y);
	const float Speed = FMath::Min(1.f, static_cast<float>(LocalVelocity.Size2D()));

	StridePhase = FMath::Fmod(StridePhase + Speed * DeltaSeconds * 3.1f * UE_TWO_PI, UE_TWO_PI);
	CastPose *= FMath::Exp(-9.f * DeltaSeconds);
	LanternHeat *= FMath::Exp(-0.8f * DeltaSeconds);

	const float SpringDelta = FMath::Min(DeltaSeconds, 0.05f);
	SwingRate = FMath::Clamp(SwingRate, -500.f, 500.f);
	FMath::SpringDamper(Drag, DragRate, Forward, 0.f, SpringDelta, 2.4f, 0.45f);
	FMath::SpringDamper(Swing, SwingRate, Sideways * 30.f, 0.f, SpringDelta, 2.0f, 0.4f);
	const float SwingAngle = FMath::Clamp(Swing, -55.f, 55.f);

	// Doed: velter bakover med et lite sprett.
	float Fall = 0.f;
	if (!bAlive)
	{
		const float T = TimeSinceDeath / 0.42f;
		Fall = T < 1.f ? T * T : 1.f - 0.09f * FMath::Abs(FMath::Sin((T - 1.f) * 5.f)) * FMath::Exp(-(T - 1.f) * 3.f);
	}

	const float Stride = FMath::Sin(StridePhase);
	const float Bob = bAlive ? FMath::Abs(FMath::Cos(StridePhase)) * 9.f * Speed + FMath::Sin(AnimTime * 2.6f) * 1.2f * (1.f - Speed) : 0.f;
	FigureRoot->SetRelativeLocationAndRotation(FVector(0.0, 0.0, -IldriPawnPriv::HalfHeight + Bob + 16.f * Fall), FRotator(88.f * Fall, FacingYaw, 0.f));

	// Negativ pitch lener framover, positiv roll lener mot hoeyre.
	BodyPivot->SetRelativeRotation(FRotator(-13.f * Forward - 7.f * CastPose, Stride * 6.f * Speed + 14.f * CastPose, 9.f * Sideways));
	HeadPivot->SetRelativeRotation(FRotator(8.f * Forward, 0.f, FMath::Sin(AnimTime * 1.7f) * 2.f));

	// Beina foelger fartsretningen, ogsaa naar hun ser en annen vei under kast.
	const float LegPitch = Stride * 46.f;
	LeftLeg->SetRelativeRotation(FRotator(LegPitch * Forward, 0.f, -LegPitch * 0.6f * Sideways));
	RightLeg->SetRelativeRotation(FRotator(-LegPitch * Forward, 0.f, LegPitch * 0.6f * Sideways));

	// Venstre haand holder flammen og stoetes fram ved kast.
	const float ArmPitch = bAlive ? FMath::Lerp(62.f + FMath::Sin(AnimTime * 3.f) * 3.f, 104.f, CastPose) : 25.f;
	const FRotator ArmRotation(ArmPitch, 0.f, bAlive ? 18.f : 65.f);
	LeftArm->SetRelativeRotation(ArmRotation);
	RightArm->SetRelativeRotation(FRotator(-8.f + Stride * 38.f * Speed - 25.f * CastPose, 0.f, bAlive ? -20.f : -70.f));

	// Flammen staar rett opp uansett armvinkel, og slukner naar hun doer.
	const float Flicker = 1.f + 0.10f * FMath::Sin(AnimTime * 23.f) + 0.07f * FMath::Sin(AnimTime * 37.f + 1.f);
	const float FlameSize = bAlive ? 1.f + 0.45f * CastPose : FMath::Max(0.01f, 1.f - TimeSinceDeath * 3.f);
	FlamePivot->SetRelativeRotation(ArmRotation.Quaternion().Inverse() * FRotator(-22.f * Drag, 0.f, 0.f).Quaternion());
	FlamePivot->SetRelativeScale3D(FVector(FlameSize, FlameSize, FlameSize * Flicker));

	LanternPivot->SetRelativeRotation(FRotator(-22.f * Drag + Stride * 9.f * Speed, 0.f, SwingAngle * 0.5f));

	// Hestehale og kappe er kjeder der hvert ledd henger litt etter det forrige.
	const float Flutter = 3.f + 6.f * Speed;
	for (int32 Index = 0; Index < TailPivots.Num(); ++Index)
	{
		const float Wave = FMath::Sin(AnimTime * (3.f + 7.f * Speed) - Index * 0.9f) * Flutter;
		const float Pitch = Index == 0 ? -28.f - 38.f * Drag : -7.f * Drag + Wave * 0.7f;
		const float Roll = Index == 0 ? 42.f - 16.f * FMath::Abs(Drag) + SwingAngle * 0.7f : -7.f + Wave * 0.5f + SwingAngle * 0.25f;
		TailPivots[Index]->SetRelativeRotation(FRotator(Pitch, 0.f, Roll));
	}
	const float CapeDrag = FMath::Clamp(Drag, -0.15f, 1.3f);
	for (int32 Index = 0; Index < CapePivots.Num(); ++Index)
	{
		const float Wave = FMath::Sin(AnimTime * (2.4f + 8.f * Speed) - Index * 1.1f) * Flutter;
		const float Pitch = Index == 0 ? -9.f - 34.f * CapeDrag + Wave * 0.25f : -4.f * CapeDrag + Wave * 0.7f;
		CapePivots[Index]->SetRelativeRotation(FRotator(Pitch, 0.f, SwingAngle * (Index == 0 ? 0.35f : 0.15f)));
	}
}

float AIldriPawn::GetHitFlash() const
{
	// Hvite blink saa lenge hun er usaarbar etter et treff.
	const float Remaining = HitProtection / IldriPawnPriv::HitProtectionTime;
	return Remaining > 0.f ? (0.5f + 0.5f * FMath::Cos((1.f - Remaining) * 3.f * UE_TWO_PI)) * (0.35f + 0.65f * Remaining) : 0.f;
}

void AIldriPawn::TickPaint()
{
	using namespace IldriPawnPriv;
	const float Flash = GetHitFlash();

	if (Paints.IsValidIndex(LanternGlass) && Paints[LanternGlass])
	{
		const float Glow = IsAlive() ? 1.5f + 2.f * LanternHeat + 0.2f * FMath::Sin(AnimTime * 9.f) : 0.3f;
		Paints[LanternGlass]->SetScalarParameterValue(TEXT("Glow"), Glow);
	}
	if (FMath::IsNearlyEqual(Flash, PaintFlash, 0.005f)) { return; }
	PaintFlash = Flash;
	for (int32 Index = 0; Index < Paints.Num(); ++Index)
	{
		if (!Paints[Index] || Index == LanternGlass) { continue; }
		const FPaintInfo Info = GetPaint(Index);
		Paints[Index]->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(FLinearColor(Info.Color), FLinearColor::White, Flash));
		Paints[Index]->SetScalarParameterValue(TEXT("Glow"), FMath::Max(Info.Glow, Flash));
	}
}

void AIldriPawn::TickCamera(float DeltaSeconds, bool bSnap)
{
	using namespace IldriPawnPriv;
	// Stopp litt foer kanten, saa skjermen ikke fylles av tomrom utenfor arenaen.
	const double Limit = Hordespill::ArenaHalfSize - 450.0;
	const FVector Location = GetActorLocation();
	const FVector Target(FMath::Clamp(Location.X, -Limit, Limit), FMath::Clamp(Location.Y, -Limit, Limit), NearCamera > 0.f ? 115.0 : 60.0);
	CameraFocus = bSnap ? Target : FMath::Lerp(CameraFocus, Target, static_cast<double>(Approach(CameraSharpness, DeltaSeconds)));

	ShakeLevel *= FMath::Exp(-7.f * DeltaSeconds);
	if (ShakeLevel < 0.01f) { ShakeLevel = 0.f; }
	ShakeTime = FMath::Fmod(ShakeTime + DeltaSeconds, 60.f);

	const FRotator Rotation(NearPitch < 0.f ? NearPitch : CameraPitch, NearYaw, 0.f);
	const FRotationMatrix Axes(Rotation);
	const UInnstillingLagring* Settings = UInnstillingLagring::Get();
	const float Amount = ShakeAmplitude * ShakeLevel * (Settings ? Settings->GetScreenShake() : 1.f);
	const float Wanted = NearCamera > 0.f ? NearCamera : CameraDistance * (Settings ? Settings->GetCameraScale() : 1.f);
	const FVector Shake = Axes.GetUnitAxis(EAxis::Y) * (Amount * FMath::PerlinNoise1D(ShakeTime * 19.f))
		+ Axes.GetUnitAxis(EAxis::Z) * (Amount * FMath::PerlinNoise1D(ShakeTime * 19.f + 71.3f));
	const FVector Focus = FMath::Lerp(CameraFocus, FVector(CloseUpPlace.X, CloseUpPlace.Y, CloseUpHeight), static_cast<double>(CloseUp));
	Camera->SetWorldLocationAndRotation(Focus - Rotation.Vector() * FMath::Lerp(Wanted, CloseUpDistance, CloseUp) + Shake, Rotation);
}

// --- Plassholderfigur ---

USceneComponent* AIldriPawn::AddPivot(USceneComponent* Parent, const FVector& Offset)
{
	USceneComponent* Pivot = NewObject<USceneComponent>(this);
	Pivot->SetMobility(EComponentMobility::Movable);
	Pivot->SetupAttachment(Parent);
	Pivot->SetRelativeLocation(Offset);
	Pivot->RegisterComponent();
	return Pivot;
}

void AIldriPawn::AddPart(USceneComponent* Parent, UStaticMesh* Mesh, int32 Paint, const FVector& Offset, const FVector& Size, const FRotator& Rotation)
{
	if (!Mesh) { return; }
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetupAttachment(Parent);
	Part->SetStaticMesh(Mesh);
	Part->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCanEverAffectNavigation(false);
	// Grunnformene er 100 cm.
	Part->SetRelativeLocationAndRotation(Offset, Rotation);
	Part->SetRelativeScale3D(Size / 100.0);
	if (Paints.IsValidIndex(Paint) && Paints[Paint]) { Part->SetMaterial(0, Paints[Paint]); }
	Part->RegisterComponent();
}

void AIldriPawn::BuildFigure()
{
	using namespace IldriPawnPriv;
	if (FigureRoot) { return; }

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMesh* Tube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UStaticMesh* Cone = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));

	UMaterialInterface* Toon = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonMaterialPath);
	if (!Toon) { Toon = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")); }
	Paints.SetNum(PaintCount);
	for (int32 Index = 0; Toon && Index < PaintCount; ++Index)
	{
		const FPaintInfo Info = GetPaint(Index);
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Toon, this);
		if (!Material) { continue; }
		Material->SetVectorParameterValue(TEXT("Color"), FLinearColor(Info.Color));
		Material->SetScalarParameterValue(TEXT("Glow"), Info.Glow);
		Paints[Index] = Material;
	}

	// +X er framover, +Y er hennes hoeyre side, foettene staar i Z = 0.
	FigureRoot = AddPivot(Capsule, FVector(0.0, 0.0, -HalfHeight));
	BodyPivot = AddPivot(FigureRoot, FVector(0.0, 0.0, 82.0));

	// Bein: moerke bukser, kremhvite stoevler med gullkant.
	LeftLeg = AddPivot(FigureRoot, FVector(0.0, -11.0, 82.0));
	RightLeg = AddPivot(FigureRoot, FVector(0.0, 11.0, 82.0));
	for (USceneComponent* Leg : { LeftLeg.Get(), RightLeg.Get() })
	{
		AddPart(Leg, Tube, Navy, FVector(0, 0, -20), FVector(17, 17, 42));
		AddPart(Leg, Tube, Cream, FVector(0, 0, -57), FVector(20, 20, 36));
		AddPart(Leg, Tube, Gold, FVector(0, 0, -39), FVector(23, 23, 5));
		AddPart(Leg, Ball, Navy, FVector(6, 0, -75), FVector(32, 20, 14));
	}

	// Overkropp: moerkeblaa, med kremhvit vest og gulldetaljer.
	AddPart(BodyPivot, Tube, Navy, FVector(0, 0, 22), FVector(30, 38, 44));
	AddPart(BodyPivot, Ball, Navy, FVector(0, 0, 41), FVector(34, 52, 26));
	AddPart(BodyPivot, Cube, Cream, FVector(2, -15, 26), FVector(33, 11, 46));
	AddPart(BodyPivot, Cube, Cream, FVector(2, 15, 26), FVector(33, 11, 46));
	AddPart(BodyPivot, Tube, Cream, FVector(-1, 0, 52), FVector(32, 38, 9));
	AddPart(BodyPivot, Tube, Skin, FVector(2, 0, 54), FVector(15, 15, 12));
	AddPart(BodyPivot, Ball, Gold, FVector(16, 0, 34), FVector(5, 5, 5));
	AddPart(BodyPivot, Ball, Gold, FVector(16, 0, 22), FVector(5, 5, 5));
	AddPart(BodyPivot, Ball, Gold, FVector(0, 28, 46), FVector(27, 25, 20));
	AddPart(BodyPivot, Tube, Red, FVector(0, 0, 2), FVector(35, 43, 8));
	AddPart(BodyPivot, Cube, Gold, FVector(17, 0, 2), FVector(5, 14, 10));
	AddPart(BodyPivot, Cube, Cream, FVector(3, -16, -16), FVector(28, 7, 34), FRotator(0, 0, 12));
	AddPart(BodyPivot, Cube, Cream, FVector(3, 16, -16), FVector(28, 7, 34), FRotator(0, 0, -12));
	AddPart(BodyPivot, Cube, Red, FVector(18, 0, -17), FVector(3, 13, 32));

	// Hode: haaret dekker det meste sett ovenfra.
	HeadPivot = AddPivot(BodyPivot, FVector(0.0, 0.0, 54.0));
	AddPart(HeadPivot, Ball, Skin, FVector(5, 0, 18), FVector(34, 34, 36));
	AddPart(HeadPivot, Ball, Red, FVector(-3, 0, 24), FVector(44, 45, 42));
	AddPart(HeadPivot, Ball, Navy, FVector(21, -7, 17), FVector(4, 5, 8));
	AddPart(HeadPivot, Ball, Navy, FVector(21, 7, 17), FVector(4, 5, 8));
	AddPart(HeadPivot, Cone, Orange, FVector(10, -19, 5), FVector(11, 11, 26), FRotator(180, 0, 0));
	AddPart(HeadPivot, Cone, Orange, FVector(10, 19, 5), FVector(11, 11, 26), FRotator(180, 0, 0));
	AddPart(HeadPivot, Cone, Gold, FVector(-1, -17, 39), FVector(15, 15, 14), FRotator(0, 0, -35));
	AddPart(HeadPivot, Cone, Red, FVector(4, 3, 47), FVector(4, 4, 14), FRotator(-35, 0, 15));

	// Hoey sidehestehale paa venstre side, oransje i tuppen.
	USceneComponent* TailParent = HeadPivot;
	FVector TailOffset(-8, -17, 35);
	constexpr int32 TailCount = 5;
	for (int32 Index = 0; Index < TailCount; ++Index)
	{
		USceneComponent* Pivot = AddPivot(TailParent, TailOffset);
		TailPivots.Add(Pivot);
		const double Width = 23.0 - Index * 1.5;
		if (Index < TailCount - 1) { AddPart(Pivot, Ball, Red, FVector(0, 0, -TailLength * 0.5), FVector(Width, Width, TailLength + 11.0)); }
		else { AddPart(Pivot, Cone, Orange, FVector(0, 0, -TailLength * 0.6), FVector(Width, Width, TailLength + 13.0), FRotator(180, 0, 0)); }
		TailParent = Pivot;
		TailOffset = FVector(0, 0, -TailLength);
	}

	// Kappe som blir bredere nedover, med oransje kant.
	USceneComponent* CapeParent = BodyPivot;
	FVector CapeOffset(-18, 0, 48);
	constexpr int32 CapeCount = 4;
	for (int32 Index = 0; Index < CapeCount; ++Index)
	{
		USceneComponent* Pivot = AddPivot(CapeParent, CapeOffset);
		CapePivots.Add(Pivot);
		const bool bEdge = Index == CapeCount - 1;
		const double Length = bEdge ? CapeLength * 0.6 : CapeLength;
		AddPart(Pivot, Cube, bEdge ? Orange : Red, FVector(0, 0, -Length * 0.5), FVector(3.5, 42.0 + Index * 7.0, Length + 1.5));
		CapeParent = Pivot;
		CapeOffset = FVector(0, 0, -CapeLength);
	}

	// Venstre arm: kremhvitt erme og hanske som holder flammen.
	LeftArm = AddPivot(BodyPivot, FVector(0.0, -25.0, 42.0));
	AddPart(LeftArm, Tube, Navy, FVector(0, 0, -10), FVector(14, 14, 24));
	AddPart(LeftArm, Tube, Cream, FVector(0, 0, -30), FVector(18, 18, 24));
	AddPart(LeftArm, Tube, Gold, FVector(0, 0, -43), FVector(15, 15, 4));
	AddPart(LeftArm, Ball, Navy, FVector(0, 0, -50), FVector(14, 14, 14));
	FlamePivot = AddPivot(LeftArm, FVector(0.0, 0.0, -51.0));
	AddPart(FlamePivot, Ball, FlameOuter, FVector(0, 0, 17), FVector(24, 24, 24));
	AddPart(FlamePivot, Cone, FlameInner, FVector(0, 0, 34), FVector(18, 18, 28));

	// Hoeyre arm: gullbeskytter.
	RightArm = AddPivot(BodyPivot, FVector(0.0, 25.0, 42.0));
	AddPart(RightArm, Tube, Navy, FVector(0, 0, -10), FVector(14, 14, 24));
	AddPart(RightArm, Tube, Gold, FVector(0, 0, -30), FVector(17, 17, 22));
	AddPart(RightArm, Ball, Navy, FVector(0, 0, -47), FVector(13, 13, 14));

	// Lykta i beltet.
	LanternPivot = AddPivot(BodyPivot, FVector(12.0, 27.0, 0.0));
	AddPart(LanternPivot, Tube, Gold, FVector(0, 0, -6), FVector(18, 18, 5));
	AddPart(LanternPivot, Tube, LanternGlass, FVector(0, 0, -16), FVector(15, 15, 16));
	AddPart(LanternPivot, Tube, Gold, FVector(0, 0, -25), FVector(18, 18, 4));
}
