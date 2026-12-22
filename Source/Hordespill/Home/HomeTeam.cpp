#include "HomeTeam.h"

#include "../HordeRoster.h"
#include "../IldriFigure.h"
#include "../Meny/MenyFigurer.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Misc/PackageName.h"
#include "TeamSpots.h"

namespace
{
	constexpr float LookSeconds = 2.2f;
	/** Litt vendt mot den som spilles, ogsaa naar ingenting skjer. */
	constexpr float RestLook = 0.3f;
	/** De uten plass staar under bakken, saa et bytte ikke maa bygge noe. */
	const FVector Away(0.0, 0.0, -5000.0);

	void AddPath(TArray<FSoftObjectPath>& Paths, const FString& Name)
	{
		if (Name.IsEmpty()) { return; }
		Paths.Add(FSoftObjectPath(Name.Contains(TEXT(".")) ? Name : Name + TEXT(".") + FPackageName::GetShortName(Name)));
	}
}

AHomeTeam::AHomeTeam()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Rot")));
}

void AHomeTeam::BeginPlay()
{
	Super::BeginPlay();
	const UHordeRoster& Roster = UHordeRoster::Get();
	for (const FMenyFigur& Each : MenyFigurer::All())
	{
		const FHordeCharacter* Character = Roster.Find(Each.Id);
		TSharedPtr<FStreamableHandle> Handle;
		if (Character && UHordeRoster::HasModel(*Character) && UHordeRoster::IsPlayable(*Character))
		{
			TArray<FSoftObjectPath> Paths;
			AddPath(Paths, Character->Model);
			AddPath(Paths, Character->Idle);
			for (const FString& Act : Roster.GetIdleActs(*Character)) { AddPath(Paths, Act); }
			Handle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths);
		}
		Loading.Add(Handle);
		Figures.Add(nullptr);
		CanStand.Add(false);
	}
}

void AHomeTeam::EndPlay(const EEndPlayReason::Type Reason)
{
	Loading.Reset();
	Super::EndPlay(Reason);
}

void AHomeTeam::BuildNext()
{
	for (int32 Index = 0; Index < Loading.Num(); ++Index)
	{
		if (!Loading[Index] || !Loading[Index]->HasLoadCompleted()) { continue; }
		UIldriFigure* Figure = NewObject<UIldriFigure>(this);
		Figure->SetupAttachment(RootComponent);
		Figure->RegisterComponent();
		Figure->SetWorldLocation(Away);
		CanStand[Index] = Figure->Build(*UHordeRoster::Get().Find(MenyFigurer::All()[Index].Id));
		if (CanStand[Index]) { Figures[Index] = Figure; }
		else { Figure->DestroyComponent(); }
		// Tegneseriestilen med en gang, landskapet merker nye deler bare to ganger i sekundet.
		ForEachComponent<UPrimitiveComponent>(false, [](UPrimitiveComponent* Part) { Part->SetRenderCustomDepth(true); });
		// Figuren holder paa modellen selv naa.
		Loading[Index].Reset();
		Shown.Reset();
		return;
	}
}

void AHomeTeam::UpdateTeam(int32 Selected, bool bShown, bool bCalled, float DeltaSeconds)
{
	BuildNext();
	const TArray<int32> Before = Spots;
	TeamSpots::Assign(Spots, CanStand, Selected);
	if (LastSelected != Selected)
	{
		if (LastSelected != INDEX_NONE) { LookTime = LookSeconds; }
		LastSelected = Selected;
	}
	if (bShown) { LookTime = FMath::Max(0.f, LookTime - DeltaSeconds); }
	Look = FMath::FInterpTo(Look, bCalled || LookTime > 0.f ? 1.f : RestLook, DeltaSeconds, 3.5f);

	for (int32 Index = 0; Index < Figures.Num(); ++Index)
	{
		if (!Figures[Index]) { continue; }
		const int32 Spot = Spots.Find(Index);
		if (Spot != Before.Find(Index))
		{
			Figures[Index]->SetWorldLocation(Spot == INDEX_NONE ? Away : FVector(FVector2D(TeamSpots::GetPlace(Spot)), 0.0));
			Figures[Index]->SnapFigure();
		}
		if (!bShown || Spot == INDEX_NONE) { continue; }
		FIldriFigureState State;
		State.FacingYaw = TeamSpots::GetYaw(Spot, Look);
		State.FlameLit = 0.f;
		State.bLively = true;
		Figures[Index]->UpdateFigure(State, DeltaSeconds);
	}
	SetShown(bShown);
}

void AHomeTeam::SetShown(bool bShow)
{
	if (Shown.IsSet() && Shown.GetValue() == bShow) { return; }
	Shown = bShow;
	SetActorHiddenInGame(!bShow);
	ForEachComponent<USkeletalMeshComponent>(false, [bShow](USkeletalMeshComponent* Part) { Part->SetComponentTickEnabled(bShow); });
}
