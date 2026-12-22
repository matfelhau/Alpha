#include "TeamManager.h"

#include "../AbilityManager.h"
#include "../HordeGameMode.h"
#include "../HordeManager.h"
#include "../HordespillTypes.h"
#include "../IldriFigure.h"
#include "../IldriPawn.h"
#include "../Meny/InnstillingLagring.h"
#include "../Meny/RundeVisning.h"
#include "../Upgrades/UpgradeSim.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"

namespace TeamLook
{
	constexpr float PressMemory = 0.15f;
	constexpr float SideStep = 150.f;
	constexpr float AimRange = 900.f;
	const EHordeDamage Sources[TeamRules::NumHelpers] = { EHordeDamage::AssistOne, EHordeDamage::AssistTwo };
}

ATeamManager::ATeamManager()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
}

void ATeamManager::ResetForRun()
{
	// Laget kan vaere byttet, og leses foerst naar runden er i gang.
	bReady = false;
}

void ATeamManager::ClearFigures()
{
	for (UIldriFigure* Figure : Figures)
	{
		if (!Figure) { continue; }
		// Kropp og haar er egne komponenter og forsvinner ikke av seg selv.
		TArray<USceneComponent*> Parts;
		Figure->GetChildrenComponents(true, Parts);
		for (USceneComponent* Part : Parts) { Part->DestroyComponent(); }
		Figure->DestroyComponent();
	}
	Figures.Reset();
}

void ATeamManager::BuildFigure(int32 Index)
{
	Figures.Add(nullptr);
	const FHordeCharacter* Character = UHordeRoster::Get().Find(Helpers[Index].Id);
	if (!Character || !UHordeRoster::HasModel(*Character)) { return; }
	UIldriFigure* Figure = NewObject<UIldriFigure>(this);
	Figure->SetupAttachment(RootComponent);
	Figure->RegisterComponent();
	if (!Figure->Build(*Character))
	{
		Figure->DestroyComponent();
		return;
	}
	Figures[Index] = Figure;
	ShowFigure(Index, false);
}

void ATeamManager::ShowFigure(int32 Index, bool bShow)
{
	UIldriFigure* Figure = Figures[Index];
	if (!Figure) { return; }
	Figure->SetVisibility(bShow, true);
	TArray<USceneComponent*> Parts;
	Figure->GetChildrenComponents(true, Parts);
	for (USceneComponent* Part : Parts)
	{
		if (UPrimitiveComponent* Drawn = Cast<UPrimitiveComponent>(Part)) { Drawn->SetRenderCustomDepth(true); }
	}
}

void ATeamManager::Press(int32 Helper)
{
	if (Helpers.IsValidIndex(Helper)) { Helpers[Helper].Pressed = TeamLook::PressMemory; }
}

void ATeamManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	AIldriPawn* Ildri = GameMode ? GameMode->GetIldri() : nullptr;
	const UHordeSelection* Selection = UHordeSelection::Get(this);
	if (!Ildri || !Selection || !GameMode->GetHorde() || !GameMode->GetAbilities()) { return; }
	if (!bLinked)
	{
		bLinked = true;
		AddTickPrerequisiteActor(Ildri);
		AddTickPrerequisiteActor(GameMode->GetHorde());
	}
	if (!bReady)
	{
		bReady = true;
		TArray<FName> Before;
		for (const FHelper& Helper : Helpers) { Before.Add(Helper.Id); }
		const TArray<FName> Now = Selection->GetHelpers();
		Helpers.Reset();
		for (const FName& Id : Now)
		{
			const FHordeCharacter* Character = UHordeRoster::Get().Find(Id);
			FHelper& Helper = Helpers.AddDefaulted_GetRef();
			Helper.Id = Id;
			Helper.Name = Character->Name;
			Helper.Ability = TeamRules::GetAssist(Character->Abilities);
			Helper.Element = Selection->GetElement(Id);
			Helper.Cooldown.Length = TeamRules::Cooldown;
		}
		// Modellene bygges bare paa nytt naar laget er byttet.
		if (Before != Now || Figures.Num() != Helpers.Num())
		{
			ClearFigures();
			for (int32 Index = 0; Index < Helpers.Num(); ++Index) { BuildFigure(Index); }
		}
		for (int32 Index = 0; Index < Helpers.Num(); ++Index) { ShowFigure(Index, false); }
	}

	const bool bFighting = Ildri->IsAlive() && !GameMode->IsRunOver();
	for (int32 Index = 0; Index < Helpers.Num(); ++Index)
	{
		FHelper& Helper = Helpers[Index];
		if (bFighting) { Helper.Cooldown.Step(DeltaSeconds * GameMode->GetFactors().AttackSpeed); }
		// Automatiske kjoeringer lar dem komme en om gangen.
		const bool bAuto = Ildri->IsAutopilot() && GameMode->GetRunTime() > 3.f + 6.f * Index;
		if (bFighting && (Helper.Pressed > 0.f || bAuto) && Helper.Cooldown.TryUse())
		{
			Helper.Pressed = 0.f;
			Enter(Index);
		}
		Helper.Pressed = FMath::Max(0.f, Helper.Pressed - DeltaSeconds);

		if (Helper.Age < 0.f) { continue; }
		Helper.Age += DeltaSeconds;
		if (Helper.Age >= TeamRules::StayTime)
		{
			Helper.Age = -1.f;
			ShowFigure(Index, false);
			continue;
		}
		if (UIldriFigure* Figure = Figures[Index])
		{
			// Spretter opp, og krymper bort igjen.
			const double In = FMath::Clamp(Helper.Age / TeamRules::EnterTime, 0.f, 1.f);
			const double Out = FMath::Clamp((TeamRules::StayTime - Helper.Age) / 0.2f, 0.f, 1.f);
			Figure->SetWorldScale3D(FVector(FMath::Max(0.01, FMath::Min(In + 0.2 * FMath::Sin(In * UE_DOUBLE_PI), Out))));
			FIldriFigureState State;
			State.FacingYaw = Helper.Yaw;
			State.TimeSinceCast = Helper.Age;
			State.CastPose = FMath::Exp(-5.f * Helper.Age);
			State.Sweep = 0;
			State.SweepCount = 1;
			State.SweepTime = Helper.Age;
			Figure->UpdateFigure(State, DeltaSeconds);
		}
	}
}

const FHelperBoost* ATeamManager::FindBoost(FName Id) const
{
	for (const FHelperBoost& Boost : AHordeGameMode::Get(this)->GetFactors().Helpers)
	{
		if (!Boost.Id.IsNone() && Boost.Id == Id) { return &Boost; }
	}
	return nullptr;
}

void ATeamManager::Enter(int32 Index)
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	FHelper& Helper = Helpers[Index];
	const FHelperBoost* Boost = FindBoost(Helper.Id);
	if (Boost) { Helper.Cooldown.Shorten(Boost->Wait); }
	const FVector Body = GameMode->GetIldri()->GetActorLocation();
	FVector Target = Body + FVector(-100.0, 0.0, 0.0);
	FVector Velocity = FVector::ZeroVector;
	GameMode->GetHorde()->FindNearest(Body, TeamLook::AimRange, Target, Velocity);
	const FVector Way = (Target - Body).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	// Skraatt foran spilleren, en paa hver side.
	const double Side = Index == 0 ? -1.0 : 1.0;
	FVector Place = Body + (Way * 0.5 + FVector(-Way.Y, Way.X, 0.0) * Side) * TeamLook::SideStep;
	constexpr double Limit = Hordespill::ArenaHalfSize - Hordespill::PlayerRadius;
	Place = FVector(FMath::Clamp(Place.X, -Limit, Limit), FMath::Clamp(Place.Y, -Limit, Limit), 0.0);

	Helper.Age = 0.f;
	Helper.Yaw = static_cast<float>(Way.Rotation().Yaw);
	if (UIldriFigure* Figure = Figures[Index])
	{
		Figure->SetWorldLocation(Place);
		Figure->SnapFigure();
		ShowFigure(Index, true);
	}
	GameMode->GetAbilities()->UseAssist(Helper.Ability, FVector2f(FVector2D(Place)), Helper.Element, TeamLook::Sources[Index]);
	if (Boost && Helper.Visits.Count(Boost->TwiceEvery)) { GameMode->GetAbilities()->RepeatAssist(Helper.Ability, FVector2f(FVector2D(Place)), Helper.Element, TeamLook::Sources[Index]); }
}

TArray<FRundeHjelper> ATeamManager::GetShown(float Pace) const
{
	TArray<FRundeHjelper> Shown;
	for (int32 Index = 0; Index < Helpers.Num(); ++Index)
	{
		const FHelper& Helper = Helpers[Index];
		FRundeHjelper& Card = Shown.AddDefaulted_GetRef();
		Card.Id = Helper.Id;
		Card.Element = Helper.Element;
		// Navnene i figurlisten er de som staar i menyene.
		Card.AbilityName = FName::NameToDisplayString(Helper.Ability.ToString(), false);
		Card.Ability.Icon = Helper.Ability;
		Card.Ability.Key = UInnstillingLagring::GetCurrentKeys().GetName(static_cast<EMenytast>(static_cast<int32>(EMenytast::Helper1) + Index), false);
		Card.Ability.Cooldown = Helper.Cooldown.Length / Pace;
		Card.Ability.Left = Helper.Cooldown.Left / Pace;
		if (Helper.Age >= 0.f) { Card.Helping = FMath::Clamp(1.f - Helper.Age / TeamRules::StayTime, 0.f, 1.f); }
	}
	return Shown;
}

void ATeamManager::AddDamage(TArray<TPair<FString, double>>& Damage) const
{
	const AHordeGameMode* GameMode = AHordeGameMode::Get(this);
	const AHordeManager* Horde = GameMode ? GameMode->GetHorde() : nullptr;
	for (int32 Index = 0; Horde && Index < Helpers.Num(); ++Index) { Damage.Emplace(Helpers[Index].Name, Horde->GetDamageDone(TeamLook::Sources[Index])); }
}
