#include "InkManager.h"

#include "../AbilityManager.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../HordeRoster.h"
#include "../IldriFigure.h"
#include "../IldriPawn.h"
#include "../Upgrades/HordeUpgrades.h"
#include "BlazeSim.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace InkLook
{
	const FName Ability(TEXT("LongStroke"));
	const FName Figure(TEXT("odette"));
	const TCHAR* const FigureMaterialPath = TEXT("/Game/Materialer/M_ToonFigur.M_ToonFigur");
	/** Hun maler naar en fiende er saa langt innenfor enden av stroeket. */
	constexpr float TriggerShare = 0.9f;
	constexpr int32 MaxStrokes = 6;
	constexpr int32 Dabs = 16;
	constexpr int32 Threads = 12;
	constexpr int32 Drops = 6;
	constexpr int32 DoubleParts = 16;
	constexpr int32 MaxFrozen = 300;
	constexpr float MarkTime = 0.45f;
	constexpr int32 MaxMarks = 200;
	constexpr int32 Splash = 28;
	constexpr int32 MaxBalls = MaxStrokes * (Dabs + Threads + Drops) + DoubleParts + MaxFrozen * 2 + 1 + MaxMarks * 2 + Splash;
	constexpr int32 MaxCones = MaxFrozen + Splash * 2;
	constexpr float PopTime = 0.2f;
	/** Den ene roede streken i Final Page. */
	constexpr double LineLength = 3200.0;
	constexpr double LineAngle = 0.45;
	constexpr float HitKick = 0.05f;
	constexpr float BurstKick = 0.4f;
	constexpr float PageKick = 0.25f;
	constexpr float StrikeKick = 0.02f;
	const FColor Paper(0xF2, 0xEC, 0xDE);
}

AInkManager::AInkManager() : Page(InkNumbers::GetFinalPage())
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	BallMesh = FInstancePool::Make(*this, TEXT("BlekkKuler"));
	ConeMesh = FInstancePool::Make(*this, TEXT("BlekkKjegler"));
}

void AInkManager::BeginPlay()
{
	Super::BeginPlay();
	Balls.SetUp(BallMesh, TEXT("/Engine/BasicShapes/Sphere.Sphere"), InkLook::MaxBalls);
	Cones.SetUp(ConeMesh, TEXT("/Engine/BasicShapes/Cone.Cone"), InkLook::MaxCones);
}

void AInkManager::ResetForRun()
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (Draft.IsActive() && GameMode && GameMode->GetHorde()) { GameMode->GetHorde()->GetSim().ClearLure(); }
	Strokes.Reset();
	Draft.Reset();
	Page.Reset();
	Marks.Reset();
	ShowDouble(false);
}

void AInkManager::BuildDouble()
{
	if (bDoubleTried) { return; }
	bDoubleTried = true;
	const FHordeCharacter* Character = UHordeRoster::Get().Find(InkLook::Figure);
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, InkLook::FigureMaterialPath);
	if (!Character || !Material || !UHordeRoster::HasModel(*Character)) { return; }
	UIldriFigure* Figure = NewObject<UIldriFigure>(this);
	Figure->SetupAttachment(RootComponent);
	Figure->RegisterComponent();
	if (!Figure->Build(*Character))
	{
		Figure->DestroyComponent();
		return;
	}
	// Alt i blekk: samme materiale paa hele figuren, med alle fargene like.
	UMaterialInstanceDynamic* Ink = UMaterialInstanceDynamic::Create(Material, this);
	for (const TCHAR* Name : { TEXT("Red"), TEXT("Orange"), TEXT("Cream"), TEXT("Navy"), TEXT("Gold"), TEXT("Skin") }) { Ink->SetVectorParameterValue(Name, FLinearColor(ElementLook::Ink)); }
	TArray<USceneComponent*> Parts;
	Figure->GetChildrenComponents(true, Parts);
	for (USceneComponent* Part : Parts)
	{
		USkeletalMeshComponent* Body = Cast<USkeletalMeshComponent>(Part);
		if (!Body) { continue; }
		Body->SetRenderCustomDepth(true);
		for (int32 Slot = 0; Slot < Body->GetNumMaterials(); ++Slot) { Body->SetMaterial(Slot, Ink); }
	}
	Double = Figure;
	Double->SetVisibility(false, true);
}

void AInkManager::ShowDouble(bool bShow)
{
	if (!Double || bShow == bDoubleShown) { return; }
	bDoubleShown = bShow;
	Double->SetVisibility(bShow, true);
}

void AInkManager::PlaceDouble(const FVector2f& Place, EHordeDamage Source)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	const AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	if (!Horde || !Ildri) { return; }
	DraftSource = Source;
	Draft.Begin(Place);
	Horde->GetSim().SetLure(Place, Draft.GetSettings().LureRadius, Draft.GetSettings().Time);
	const FVector Body(Place.X, Place.Y, 0.0);
	FVector Target = Body + FVector(-100.0, 0.0, 0.0);
	FVector TargetVelocity = FVector::ZeroVector;
	Horde->FindNearest(Body, Draft.GetSettings().LureRadius, Target, TargetVelocity);
	DoubleYaw = static_cast<float>((Target - Body).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector).Rotation().Yaw);
	BuildDouble();
	if (Double)
	{
		Double->SetWorldLocation(Body);
		Double->SnapFigure();
	}
	ShowDouble(true);
}

bool AInkManager::HasInked(int32 Count) const
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	return Horde && FFrozenSim::HasAtLeast(Horde->GetSim(), EHordeEffect::Inked, Count);
}

bool AInkManager::TurnPage(const FVector2f& Center)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Horde || !Page.Begin(Horde->GetSim(), EHordeEffect::Inked, Center)) { return false; }
	PageCenter = Center;
	if (AIldriPawn* Ildri = GameMode->GetIldri()) { Ildri->AddCameraKick(InkLook::PageKick); }
	return true;
}

void AInkManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	if (!Ildri || !Horde) { return; }
	if (!bLinked)
	{
		// Etter evnene, saa et trykk virker i samme bilde.
		bLinked = true;
		AddTickPrerequisiteActor(Ildri);
		AddTickPrerequisiteActor(Horde);
		if (GameMode->GetAbilities()) { AddTickPrerequisiteActor(GameMode->GetAbilities()); }
	}
	Clock = FMath::Fmod(Clock + DeltaSeconds, 1000.f);
	const bool bFighting = Ildri->IsAlive() && !GameMode->IsRunOver();
	if (!bFighting) { ResetForRun(); }

	const FUpgradeFactors& Factors = GameMode->GetFactors();
	const FLongStrokeSettings& Settings = Strokes.GetSettings();
	if (bFighting && UHordeSelection::HasAbility(this, InkLook::Ability))
	{
		// Foer den trengs, saa Q ikke hakker foerste gang.
		BuildDouble();
		const FVector Body = Ildri->GetActorLocation();
		FVector Target = FVector::ZeroVector;
		FVector TargetVelocity = FVector::ZeroVector;
		const bool bTarget = Horde->FindNearest(Body, Settings.Length * Factors.Area * InkLook::TriggerShare, Target, TargetVelocity);
		if (Strokes.TickTrigger(DeltaSeconds, bTarget, Factors.AttackSpeed))
		{
			const FVector Direction = (Target - Body).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
			const FVector2f Place = FVector2f(FVector2D(Body));
			Strokes.Paint(Place, FVector2f(FVector2D(Direction)), Factors.Area * GameMode->GetUpgrades()->GetWeapon().NextAttack().Area, GameMode->RollCrit());
			Ildri->NotifyCast(Direction);
		}
	}
	bool bHit = false;
	Strokes.Step(DeltaSeconds, [&](FLongStrokeSim::FStroke& Stroke, const FVector2f& Painted)
	{
		const FVector2f Half = Painted * 0.5f;
		const FVector2f Middle = Stroke.Start + Half;
		const float Reach = FMath::Sqrt(Half.SizeSquared()) + Stroke.Radius;
		Horde->HitInCircle(FVector(Middle.X, Middle.Y, 0.0), Reach, Settings.Damage * Factors.Damage * Stroke.Strength, Settings.Knockback * GameMode->GetUpgrades()->GetWeapon().GetKnockback(), EHordeEffect::Inked, Stroke.Struck,
			[&](const FVector2f& Offset, float EnemyRadius) { return IsNearSegment(Offset + Half, Painted, Stroke.Radius + EnemyRadius); }, [&bHit](const FHordeHit&) { bHit = true; });
	});
	if (bHit) { Ildri->AddCameraKick(InkLook::HitKick); }

	if (Draft.Step(DeltaSeconds))
	{
		const FSecondDraftSettings& Numbers = Draft.GetSettings();
		const float Radius = Numbers.Radius * Factors.Area;
		Horde->GetSim().ClearLure();
		Horde->HitBurst(Draft.GetCenter(), Radius, Numbers.Damage * Factors.Damage, 0.f, Numbers.Knockback, EHordeEffect::Inked, DraftSource);
		Marks.Add({ Draft.GetCenter(), Radius, 0.f });
		Ildri->AddCameraKick(InkLook::BurstKick);
		ShowDouble(false);
	}
	Page.Step(DeltaSeconds, Horde->GetSim(), Factors.Damage, EHordeDamage::Burst, [&](const FVector2f& Struck)
	{
		if (Marks.Num() < InkLook::MaxMarks) { Marks.Add({ Struck, 0.f, 0.f }); }
		Ildri->AddCameraKick(InkLook::StrikeKick);
	});

	if (Double && Draft.IsActive())
	{
		// Spretter opp av blekket. Like foer den sprekker, svulmer den.
		const double In = FMath::Clamp(Draft.GetAge() / InkLook::PopTime, 0.f, 1.f);
		const double Swell = FMath::Clamp(1.0 - (Draft.GetSettings().Time - Draft.GetAge()) / 0.3, 0.0, 1.0);
		Double->SetWorldScale3D(FVector(FMath::Max(0.01, In + 0.2 * FMath::Sin(In * UE_DOUBLE_PI) + 0.25 * Swell)));
		FIldriFigureState State;
		State.FacingYaw = DoubleYaw;
		Double->UpdateFigure(State, DeltaSeconds);
	}

	Balls.Begin();
	Cones.Begin();
	DrawStrokes();
	DrawDouble();
	DrawPage();
	DrawMarks();
	Balls.Flush();
	Cones.Flush();
	for (int32 Index = Marks.Num() - 1; Index >= 0; --Index)
	{
		Marks[Index].Age += DeltaSeconds;
		if (Marks[Index].Age >= InkLook::MarkTime) { Marks.RemoveAtSwap(Index, EAllowShrinking::No); }
	}
}

void AInkManager::DrawStrokes()
{
	const FLinearColor Ink(ElementLook::Ink);
	const FLinearColor Red(ElementLook::Crimson);
	const FLongStrokeSettings& Settings = Strokes.GetSettings();
	int32 Drawn = 0;
	for (const FLongStrokeSim::FStroke& Stroke : Strokes.GetStrokes())
	{
		if (++Drawn > InkLook::MaxStrokes) { break; }
		const double Share = Strokes.GetShare(Stroke);
		const double Dry = FMath::Clamp((Stroke.Age - Settings.Time) / Settings.FadeTime, 0.0, 1.0);
		const FVector Start(Stroke.Start.X, Stroke.Start.Y, 0.0);
		const FVector Along(Stroke.Along.X, Stroke.Along.Y, 0.0);
		const double Length = Along.Size2D();
		const FVector Way = Along.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		const FVector Side(-Way.Y, Way.X, 0.0);
		const double Yaw = FMath::Atan2(Way.Y, Way.X);
		// Baandet svinger seg som et penselstroek, og er smalest i begge endene.
		auto Bend = [&](double At) { return FMath::Sin(At * UE_DOUBLE_PI * 1.6 + 0.4) * Stroke.Radius * 0.35; };
		for (int32 Dab = 0; Dab < InkLook::Dabs; ++Dab)
		{
			const double At = (Dab + 0.5) / InkLook::Dabs;
			if (At > Share) { break; }
			const double Wide = Stroke.Radius * 2.0 * FMath::Sqrt(FMath::Sin(UE_DOUBLE_PI * FMath::Min(0.92, At * 0.8 + 0.12))) * (1.0 - Dry * Dry);
			Balls.Push(Start + Way * (Length * At) + Side * Bend(At) + FVector(0.0, 0.0, 34.0), FVector(Length / InkLook::Dabs * 2.2, Wide, 16.0), FQuat(FVector::UpVector, Yaw), Ink, 0.f);
		}
		for (int32 Thread = 0; Thread < InkLook::Threads; ++Thread)
		{
			const double At = (Thread + 0.5) / InkLook::Threads;
			if (At > Share) { break; }
			Balls.Push(Start + Way * (Length * At) + Side * (Bend(At) * 1.4 - Stroke.Radius * 0.55) + FVector(0.0, 0.0, 52.0), FVector(Length / InkLook::Threads * 1.7, 11.0 * (1.0 - Dry), 9.0), FQuat(FVector::UpVector, Yaw), Red, 1.6f);
		}
		for (int32 Drop = 0; Drop < InkLook::Drops; ++Drop)
		{
			const double At = (Drop + 0.7) / InkLook::Drops;
			if (At > Share) { break; }
			const double Out = (Drop % 2 == 0 ? 1.0 : -1.0) * Stroke.Radius * (1.1 + 0.25 * FMath::Sin(Drop * 2.9));
			Balls.Push(Start + Way * (Length * At) + Side * Out + FVector(0.0, 0.0, 40.0), FVector((16.0 + 5.0 * (Drop % 3)) * (1.0 - Dry)), FQuat::Identity, Ink, 0.f);
		}
	}
}

void AInkManager::DrawDouble()
{
	if (!Draft.IsActive()) { return; }
	const FLinearColor Ink(ElementLook::Ink);
	const FLinearColor Red(ElementLook::Crimson);
	const FVector Ground(Draft.GetCenter().X, Draft.GetCenter().Y, 0.0);
	const double Grown = FMath::Clamp(Draft.GetAge() / InkLook::PopTime, 0.f, 1.f);
	Balls.Push(Ground + FVector(0.0, 0.0, 2.0), FVector(230.0 * Grown, 210.0 * Grown, 6.0), FQuat(FVector::UpVector, 0.6), Ink, 0.f);
	if (!Double)
	{
		// Uten modellen: en skikkelse av blekk.
		Balls.Push(Ground + FVector(0.0, 0.0, 85.0), FVector(75.0, 75.0, 170.0) * Grown, FQuat::Identity, Ink, 0.f);
		Balls.Push(Ground + FVector(0.0, 0.0, 185.0 * Grown), FVector(48.0 * Grown), FQuat::Identity, Ink, 0.f);
	}
	// En roed ring som krymper mot henne til den sprekker.
	constexpr int32 Beads = InkLook::DoubleParts - 3;
	const double Left = 1.0 - Draft.GetAge() / Draft.GetSettings().Time;
	for (int32 Bead = 0; Bead < Beads; ++Bead)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Bead / Beads + Clock * 1.2;
		Balls.Push(Ground + ElementLook::Around(Angle, 95.0 + 150.0 * Left, 12.0), FVector(34.0, 12.0, 9.0), FQuat(FVector::UpVector, Angle + UE_DOUBLE_HALF_PI), Red, 1.8f);
	}
}

void AInkManager::DrawPage()
{
	if (!Page.IsRunning()) { return; }
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const FHordeSim& Sim = GameMode->GetHorde()->GetSim();
	const FLinearColor Ink(ElementLook::Ink);
	const FLinearColor Paper(InkLook::Paper);
	const double Grown = FMath::Clamp(Page.GetAge() / 0.25, 0.0, 1.0);
	TBitArray<> Held;
	Held.Init(false, FHordeSim::MaxSlots);
	for (const FFrozenSim::FFrozen& One : Page.GetFrozen()) { Held[One.Slot] = true; }
	int32 Shown = 0;
	for (int32 Index = 0; Index < Sim.Num() && Shown < InkLook::MaxFrozen; ++Index)
	{
		if (!Sim.IsAlive(Index) || !Held[Sim.GetState(Index).Slot] || !Sim.HasEffect(Index, EHordeEffect::Inked)) { continue; }
		++Shown;
		const FVector2f& Place = Sim.GetPosition(Index);
		const FVector Ground(Place.X, Place.Y, 0.0);
		const double Radius = Sim.GetRadius(Index);
		// Et papir under hver av dem, med en blekkant rundt.
		Balls.Push(Ground + FVector(0.0, 0.0, 1.0), FVector(Radius * 3.7 * Grown, Radius * 3.7 * Grown, 4.0), FQuat::Identity, Ink, 0.f);
		Balls.Push(Ground + FVector(0.0, 0.0, 3.0), FVector(Radius * 3.2 * Grown, Radius * 3.2 * Grown, 5.0), FQuat::Identity, Paper, 0.5f);
		Cones.Push(Ground + FVector(0.0, 0.0, Radius * 2.0 + 70.0), FVector(20.0, 20.0, 46.0) * Grown, FQuat(FVector::ForwardVector, UE_DOUBLE_PI), Ink, 0.f);
	}
	// En eneste roed strek gjennom alle sammen, i det de treffes.
	const FFrozenSettings& Settings = Page.GetSettings();
	const double Struck = (Page.GetAge() - (Settings.FreezeTime - 0.12)) / 0.12;
	if (Struck <= 0.0) { return; }
	const double Drawn = InkLook::LineLength * FMath::Min(1.0, Struck);
	const FVector Middle(PageCenter.X, PageCenter.Y, 95.0);
	Balls.Push(Middle + ElementLook::Around(InkLook::LineAngle, (Drawn - InkLook::LineLength) * 0.5, 0.0), FVector(Drawn, 26.0, 12.0), FQuat(FVector::UpVector, InkLook::LineAngle), FLinearColor(ElementLook::Crimson), 2.6f);
}

void AInkManager::DrawMarks()
{
	const FLinearColor Ink(ElementLook::Ink);
	const FLinearColor Red(ElementLook::Crimson);
	for (const FMark& Mark : Marks)
	{
		const double Time = Mark.Age / InkLook::MarkTime;
		const double Fade = 1.0 - Time * Time;
		const FVector Ground(Mark.Position.X, Mark.Position.Y, 0.0);
		if (Mark.Radius <= 0.f)
		{
			const double Long = 260.0 * FMath::Min(1.0, Time * 5.0);
			Balls.Push(Ground + FVector(0.0, 0.0, 85.0), FVector(Long, 20.0 * Fade, 12.0), FQuat(FVector::UpVector, InkLook::LineAngle), Red, 2.4f);
			Balls.Push(Ground + FVector(0.0, 0.0, 3.0), FVector(120.0 * Fade, 100.0 * Fade, 5.0), FQuat::Identity, Ink, 0.f);
			continue;
		}
		const double Out = Mark.Radius * FMath::Sqrt(Time);
		for (int32 Part = 0; Part < InkLook::Splash; ++Part)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Part / InkLook::Splash;
			const double Reach = Out * (0.85 + 0.15 * FMath::Sin(Part * 4.3));
			Cones.Push(Ground + ElementLook::Around(Angle, Reach * 0.8, 45.0), FVector(60.0, 60.0, 190.0) * Fade, ElementLook::LeanOut(Angle, 1.25), Ink, 0.f);
			Cones.Push(Ground + ElementLook::Around(Angle + 0.11, Reach * 0.9, 60.0), FVector(16.0, 16.0, 150.0) * Fade, ElementLook::LeanOut(Angle + 0.11, 1.3), Red, 1.8f);
			Balls.Push(Ground + ElementLook::Around(Angle, Reach, 20.0 + 120.0 * FMath::Sin(Time * UE_DOUBLE_PI)), FVector((20.0 + 9.0 * (Part % 3)) * Fade), FQuat::Identity, Ink, 0.f);
		}
	}
}
