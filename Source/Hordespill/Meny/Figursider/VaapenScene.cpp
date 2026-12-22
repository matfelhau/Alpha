#include "VaapenScene.h"

#include "../../HordeRoster.h"
#include "../MenyActor.h"
#include "../MenyMelding.h"
#include "../MenyStil.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "ElementRom.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "FigurSider.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "RomScene.h"
#include "Vaapensyn.h"

namespace
{
	/** Vaapenet reist opp: lengste side opp, og den nest lengste paa tvers av bildet. */
	struct FReist
	{
		FQuat Rotation = FQuat::Identity;
		double Longest = 1.0;
		double Widest = 1.0;
	};

	FReist Raise(const FVector& Extent)
	{
		int32 Up = 0;
		for (int32 Axis = 1; Axis < 3; ++Axis) { if (Extent[Axis] > Extent[Up]) { Up = Axis; } }
		int32 Across = (Up + 1) % 3;
		if (Extent[(Up + 2) % 3] > Extent[Across]) { Across = (Up + 2) % 3; }
		FVector Long = FVector::ZeroVector;
		FVector Wide = FVector::ZeroVector;
		Long[Up] = 1.0;
		Wide[Across] = 1.0;
		return { FRotationMatrix::MakeFromZY(Long, Wide).ToQuat().Inverse(), FMath::Max(Extent[Up], 0.01), Extent[Across] };
	}
}

UVaapenScene::UVaapenScene()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bTickEvenWhenPaused = true;
}

UVaapenScene& UVaapenScene::Get(AActor& Menu)
{
	if (UVaapenScene* Known = Menu.FindComponentByClass<UVaapenScene>()) { return *Known; }
	UVaapenScene* Scene = NewObject<UVaapenScene>(&Menu);
	Scene->RegisterComponent();
	return *Scene;
}

void UVaapenScene::Clear()
{
	Shown = FName();
	if (Weapon) { Weapon->DestroyComponent(); }
	if (Wall) { Wall->DestroyComponent(); }
	Weapon = nullptr;
	Wall = nullptr;
}

void UVaapenScene::Show(FName Id, int32 Stars)
{
	if (Shown == Id) { return; }
	Clear();
	// Huskes ogsaa naar modellen mangler, saa den ikke letes etter i hver rute.
	Shown = Id;
	const FHordeWeapon* Choice = UHordeRoster::Get().FindWeapon(Id);
	UStaticMesh* Mesh = Choice && UHordeRoster::HasWeaponModel(*Choice) ? LoadObject<UStaticMesh>(nullptr, *Choice->Model) : nullptr;
	if (!Mesh) { return; }
	Weapon = NewObject<UStaticMeshComponent>(GetOwner());
	Weapon->SetupAttachment(GetOwner()->GetRootComponent());
	Weapon->SetStaticMesh(Mesh);
	Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Weapon->RegisterComponent();
	Weapon->SetRenderCustomDepth(true);

	Wall = NewObject<UProceduralMeshComponent>(GetOwner());
	Wall->SetupAttachment(GetOwner()->GetRootComponent());
	Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Wall->SetCastShadow(false);
	Wall->bAffectDynamicIndirectLighting = false;
	Wall->bAffectDistanceFieldLighting = false;
	Wall->RegisterComponent();
	ElementRom::FFlate Surface;
	ElementRom::BuildRays(Surface, MenyStil::Rarity(Stars));
	Wall->CreateMeshSection(0, Surface.Places, Surface.Triangles, {}, {}, URomScene::Pack(Surface.Colors), {}, false);
	Wall->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materialer/M_ToonVertex")));
	Wall->SetRenderCustomDepth(true);
}

void UVaapenScene::TickComponent(float DeltaSeconds, ELevelTick Type, FActorComponentTickFunction* Function)
{
	Super::TickComponent(DeltaSeconds, Type, Function);
	const AMenyActor* Menu = Cast<AMenyActor>(GetOwner());
	const FMenySide* Side = Menu ? MenyMelding::FindSide(Menu->GetFlow().GetSide()) : nullptr;
	const TSharedPtr<FVaapensyn> Page = Side && Side->Id == FigurSider::Inspect ? FigurSider::GetInspection() : nullptr;
	if (!Page)
	{
		if (!Shown.IsNone()) { Clear(); }
		return;
	}
	Show(Page->GetWeapon().Id, Page->GetWeapon().Stars);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Weapon || !Player || !Player->PlayerCameraManager) { return; }

	const FVector Middle(0.0, 0.0, Height);
	const FBoxSphereBounds Bounds = Weapon->GetStaticMesh()->GetBounds();
	const FReist Raised = Raise(Bounds.BoxExtent);
	const double Scale = FVaapensyn::HalfLength / Raised.Longest;
	// Snur rundt sin egen lengde foerst, og lener seg saa. FVaapensyn::GetSpot regner likt.
	const FQuat Rotation = FQuat(FRotator(0.0, 0.0, FVaapensyn::Lean)) * FQuat(FRotator(0.0, Page->GetYaw(), 0.0)) * Raised.Rotation;
	Weapon->SetWorldScale3D(FVector(Scale));
	Weapon->SetWorldLocationAndRotation(Middle + Page->GetOffset() - Rotation.RotateVector(Bounds.Origin * Scale), Rotation);
	// Veggen foelger ikke med naar man ser paa et punkt.
	Wall->SetWorldLocationAndRotation(Middle + FVector(300.0, 0.0, 0.0), FRotator(0.0, 0.0, 3.0 * GetWorld()->GetRealTimeSeconds()));

	int32 Wide = 0;
	int32 Tall = 0;
	Player->GetViewportSize(Wide, Tall);
	const float Window = Tall > 0 ? FMath::Max(1920.f, 1080.f * static_cast<float>(Wide) / static_cast<float>(Tall)) : 1920.f;
	Page->SetScene(static_cast<float>(Raised.Widest / Raised.Longest), Player->PlayerCameraManager->GetCameraLocation() - Middle, Window);
}
