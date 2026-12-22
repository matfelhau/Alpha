#include "NightManager.h"

#include "../AbilityManager.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../HordeRoster.h"
#include "../IldriPawn.h"
#include "../Upgrades/HordeUpgrades.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"

namespace NightLook
{
	const FName Ability(TEXT("Nightfall"));
	/** Hun slaar naar en fiende er saa langt innenfor det ytterste. */
	constexpr float TriggerShare = 0.9f;
	constexpr int32 Petals = 26;
	constexpr int32 MaxFans = 4;
	constexpr int32 SavedMarks = 250;
	constexpr int32 Orbit = 12;
	constexpr float MarkTime = 0.45f;
	constexpr int32 MaxMarks = 160;
	constexpr int32 MarkParts = 4;
	constexpr int32 MaxBalls = Petals * 3 * MaxFans + SavedMarks + Orbit + MaxMarks * 2;
	constexpr int32 MaxCones = MaxMarks * MarkParts;
	constexpr float HitKick = 0.06f;
	constexpr float MidnightKick = 0.6f;
	const FColor Dark(0x3B, 0x16, 0x6B);
}

ANightManager::ANightManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	BallMesh = FInstancePool::Make(*this, TEXT("NattKuler"));
	ConeMesh = FInstancePool::Make(*this, TEXT("NattKjegler"));
}

void ANightManager::BeginPlay()
{
	Super::BeginPlay();
	Balls.SetUp(BallMesh, TEXT("/Engine/BasicShapes/Sphere.Sphere"), NightLook::MaxBalls);
	Cones.SetUp(ConeMesh, TEXT("/Engine/BasicShapes/Cone.Cone"), NightLook::MaxCones);
}

void ANightManager::ResetForRun()
{
	Night.Reset();
	Borrow.Reset();
	Marks.Reset();
}

void ANightManager::Strike()
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	if (!Horde || !Ildri) { return; }
	const TArray<float> Saved = Borrow.TakeAll();
	const FVector2f Place = FVector2f(FVector2D(Ildri->GetActorLocation()));
	FHordeSim& Sim = Horde->GetSim();
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		const int32 Slot = Sim.GetState(Index).Slot;
		if (!Sim.IsAlive(Index) || !Saved.IsValidIndex(Slot) || Saved[Slot] <= 0.f) { continue; }
		if (Marks.Num() < NightLook::MaxMarks) { Marks.Add({ Sim.GetPosition(Index), 0.f }); }
		// Uten ekko, ellers ville den doblede skaden slaatt en gang til. Horden gir EXP for drapene i neste bilde.
		Sim.HitOne(Index, (Sim.GetPosition(Index) - Place).GetSafeNormal(), Saved[Slot], Borrow.GetSettings().MidnightKnockback, EHordeEffect::None, EHordeDamage::Burst);
	}
	Ildri->AddCameraKick(NightLook::MidnightKick);
}

void ANightManager::SpreadHelper(const FVector2f& Center, EHordeDamage Source)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	if (!GameMode) { return; }
	HelperSource = Source;
	Night.LaunchHelper(Center, GameMode->GetFactors().Area);
}

void ANightManager::Save(const FHordeSim& Sim, const TBitArray<>& Struck, const TBitArray<>& Before, float Damage)
{
	for (int32 Index = 0; Index < Sim.Num(); ++Index)
	{
		const int32 Slot = Sim.GetState(Index).Slot;
		if (Struck[Slot] && !Before[Slot] && Sim.IsAlive(Index)) { Borrow.Save(Slot, Damage); }
	}
}

void ANightManager::Tick(float DeltaSeconds)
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
	const FNightfallSettings& Settings = Night.GetSettings();
	const FVector Body = Ildri->GetActorLocation();
	const FVector2f Place = FVector2f(FVector2D(Body));
	const FHordeSim& Sim = Horde->GetSim();
	Borrow.Step(DeltaSeconds);
	if (Borrow.GetTotal() > 0.f)
	{
		TBitArray<> Alive;
		Alive.Init(false, FHordeSim::MaxSlots);
		for (int32 Index = 0; Index < Sim.Num(); ++Index) { if (Sim.IsAlive(Index)) { Alive[Sim.GetState(Index).Slot] = true; } }
		Borrow.Forget(Alive);
	}

	if (bFighting && UHordeSelection::HasAbility(this, NightLook::Ability))
	{
		FVector Target = FVector::ZeroVector;
		FVector TargetVelocity = FVector::ZeroVector;
		const bool bTarget = Horde->FindNearest(Body, Settings.Radius * Factors.Area * NightLook::TriggerShare, Target, TargetVelocity);
		if (Night.TickTrigger(DeltaSeconds, bTarget, Factors.AttackSpeed))
		{
			const FVector Direction = (Target - Body).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
			Night.Launch(Place, FVector2f(FVector2D(Direction)), Factors.Area * GameMode->GetUpgrades()->GetWeapon().NextAttack().Area, GameMode->RollCrit());
			Ildri->NotifyCast(Direction);
		}
	}
	bool bHit = false;
	Night.Step(DeltaSeconds, [&](FNightfallSim::FFan& Fan, float Reach)
	{
		const bool bSave = Borrow.IsSaving() && !Fan.bHelper;
		TBitArray<> Before;
		if (bSave) { Before = Fan.Struck; }
		const float Damage = Settings.Damage * Factors.Damage * Fan.Strength;
		const float Knockback = Settings.Knockback * (Fan.bHelper ? 1.f : GameMode->GetUpgrades()->GetWeapon().GetKnockback());
		Horde->HitInCircle(FVector(Fan.Center.X, Fan.Center.Y, 0.0), Reach, bSave ? 0.f : Damage, Knockback, bSave ? EHordeEffect::None : EHordeEffect::Echo, Fan.Struck,
			[&Fan](const FVector2f& Offset, float EnemyRadius) { return FNightfallSim::IsInFan(Fan, Offset, EnemyRadius); }, [&bHit](const FHordeHit&) { bHit = true; }, Fan.bHelper ? HelperSource : EHordeDamage::Basic);
		if (bSave) { Save(Sim, Fan.Struck, Before, Damage); }
	});
	if (bHit) { Ildri->AddCameraKick(NightLook::HitKick); }

	Balls.Begin();
	Cones.Begin();
	DrawFans();
	DrawSaving(Sim, Place);
	DrawMarks();
	Balls.Flush();
	Cones.Flush();
	for (int32 Index = Marks.Num() - 1; Index >= 0; --Index)
	{
		Marks[Index].Age += DeltaSeconds;
		if (Marks[Index].Age >= NightLook::MarkTime) { Marks.RemoveAtSwap(Index, EAllowShrinking::No); }
	}
}

void ANightManager::DrawFans()
{
	const FLinearColor Colors[] = { FLinearColor(NightLook::Dark), FLinearColor(ElementLook::Violet), FLinearColor(ElementLook::Rim) };
	const float Whole = Night.GetSettings().Time;
	int32 Drawn = 0;
	for (const FNightfallSim::FFan& Fan : Night.GetFans())
	{
		if (++Drawn > NightLook::MaxFans) { break; }
		const double Time = FMath::Min(1.f, Fan.Age / Whole);
		const FVector Ground(Fan.Center.X, Fan.Center.Y, 0.0);
		for (int32 Petal = 0; Petal < NightLook::Petals; ++Petal)
		{
			const double Angle = Fan.Facing + Fan.Arc * ((Petal + 0.5) / NightLook::Petals - 0.5);
			// Tre rader, saa viften ser tett ut hele veien.
			for (int32 Row = 0; Row < 3; ++Row)
			{
				const double Out = Fan.Radius * Time * (1.0 - 0.2 * Row);
				const double Size = (Row == 0 ? 1.0 : 0.75) * (0.5 + 0.5 * Time) * FMath::Min(1.0, (1.0 - Time) * 5.0 + 0.4);
				const FQuat Lean = FQuat(FVector::UpVector, Angle) * FQuat(FVector::ForwardVector, 0.5 + Petal * 0.7);
				Balls.Push(Ground + ElementLook::Around(Angle, Out, 60.0 + 22.0 * FMath::Sin(Petal * 1.7 + Time * 5.0)), FVector(76.0, 34.0, 11.0) * Size, Lean, Colors[(Petal + Row) % 3], (Petal + Row) % 3 == 0 ? 0.5f : 1.5f);
			}
		}
	}
}

void ANightManager::DrawSaving(const FHordeSim& Sim, const FVector2f& Player)
{
	const FLinearColor Violet(ElementLook::Violet);
	const FLinearColor Gold(ElementLook::PaleGold);
	if (Borrow.GetTotal() > 0.f)
	{
		// En liten klokkeviser over dem som har skade i vente. Jo mer, jo stoerre.
		int32 Shown = 0;
		for (int32 Index = 0; Index < Sim.Num() && Shown < NightLook::SavedMarks; ++Index)
		{
			const float Saved = Sim.IsAlive(Index) ? Borrow.GetSaved(Sim.GetState(Index).Slot) : 0.f;
			if (Saved <= 0.f) { continue; }
			++Shown;
			const FVector2f& Place = Sim.GetPosition(Index);
			const double Size = FMath::GetMappedRangeValueClamped(FVector2f(10.f, 100.f), FVector2f(0.8f, 1.6f), Saved);
			Balls.Push(FVector(Place.X, Place.Y, 150.0 + Sim.GetRadius(Index)), FVector(40.0, 11.0, 11.0) * Size, FQuat(FVector::UpVector, Clock * 3.0 + Index), Shown % 2 == 0 ? Violet : Gold, 2.f);
		}
	}
	if (!Borrow.IsSaving()) { return; }
	// Tolv kronblad rundt henne, ett for hver time. De slukner etter hvert som tiden gaar.
	const int32 Lit = FMath::CeilToInt32(NightLook::Orbit * Borrow.GetShare());
	for (int32 Hour = 0; Hour < Lit; ++Hour)
	{
		const double Angle = UE_DOUBLE_TWO_PI * Hour / NightLook::Orbit + Clock * 0.6;
		Balls.Push(FVector(Player.X, Player.Y, 0.0) + ElementLook::Around(Angle, 130.0, 95.0), FVector(44.0, 20.0, 10.0), FQuat(FVector::UpVector, Angle), Hour % 3 == 0 ? Gold : Violet, 2.f);
	}
}

void ANightManager::DrawMarks()
{
	const FLinearColor Violet(ElementLook::Violet);
	const FLinearColor Gold(ElementLook::PaleGold);
	const FLinearColor Dark(NightLook::Dark);
	for (const FMark& Mark : Marks)
	{
		const double Time = Mark.Age / NightLook::MarkTime;
		const double Fade = 1.0 - Time * Time;
		const FVector Ground(Mark.Position.X, Mark.Position.Y, 0.0);
		Balls.Push(Ground + FVector(0.0, 0.0, 60.0), FVector(150.0 * FMath::Max(0.0, 1.0 - Time * 2.2)), FQuat::Identity, Gold, 2.6f);
		Balls.Push(Ground + FVector(0.0, 0.0, 2.0), FVector(170.0 * FMath::Sqrt(Time), 170.0 * FMath::Sqrt(Time), 6.0 * Fade), FQuat::Identity, Dark, 0.4f);
		for (int32 Part = 0; Part < NightLook::MarkParts; ++Part)
		{
			const double Angle = Mark.Position.X * 0.02 + UE_DOUBLE_TWO_PI * Part / NightLook::MarkParts;
			Cones.Push(Ground + ElementLook::Around(Angle, 30.0 + 90.0 * Time, 60.0), FVector(26.0, 26.0, 120.0) * Fade, ElementLook::LeanOut(Angle, 1.2), Part % 2 == 0 ? Violet : Gold, 2.f);
		}
	}
}
