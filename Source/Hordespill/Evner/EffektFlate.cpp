#include "EffektFlate.h"

#include "Camera/PlayerCameraManager.h"
#include "EffektMesh.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

UProceduralMeshComponent* EffektFlate::Make(AActor& Owner, const FName& Name)
{
	UProceduralMeshComponent* Mesh = Owner.CreateDefaultSubobject<UProceduralMeshComponent>(Name);
	Mesh->SetupAttachment(Owner.GetRootComponent());
	Mesh->SetMobility(EComponentMobility::Movable);
	// Punktene staar i verden.
	Mesh->SetUsingAbsoluteLocation(true);
	Mesh->SetUsingAbsoluteRotation(true);
	Mesh->SetUsingAbsoluteScale(true);
	Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetCastShadow(false);
	Mesh->SetRenderCustomDepth(true);
	Mesh->bReceivesDecals = false;
	Mesh->SetVisibility(false);
	return Mesh;
}

UMaterialInterface* EffektFlate::LoadMaterial()
{
	return LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materialer/M_ToonVertex.M_ToonVertex"));
}

FVector EffektFlate::GetEye(const UWorld& World)
{
	const APlayerController* Controller = World.GetFirstPlayerController();
	return Controller && Controller->PlayerCameraManager ? Controller->PlayerCameraManager->GetCameraLocation() : FVector(-1500.0, 0.0, 1500.0);
}

void EffektFlate::Show(UProceduralMeshComponent& Mesh, const FEffektMesh& Form, UMaterialInterface* Material)
{
	const bool bShow = !Form.IsEmpty();
	Mesh.SetVisibility(bShow);
	if (!bShow) { return; }
	// Antallet punkter er alltid det samme, saa bare plassene og fargene flyttes over.
	if (Mesh.GetNumSections() > 0)
	{
		Mesh.UpdateMeshSection(0, Form.GetPlaces(), {}, {}, Form.GetColors(), {});
		return;
	}
	TArray<int32> Triangles;
	FEffektMesh::FillTriangles(Form.GetMaxRows(), Triangles);
	TArray<FVector> Normals;
	Normals.Init(FVector::UpVector, Form.GetPlaces().Num());
	Mesh.CreateMeshSection(0, Form.GetPlaces(), Triangles, Normals, {}, Form.GetColors(), {}, false);
	Mesh.SetMaterial(0, Material);
}
