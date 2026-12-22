#include "InstancePool.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "HordespillTypes.h"
#include "Materials/MaterialInterface.h"

namespace InstancePoolPriv
{
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
}

UInstancedStaticMeshComponent* FInstancePool::Make(AActor& Owner, const TCHAR* Name)
{
	UInstancedStaticMeshComponent* Made = Owner.CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	Made->SetupAttachment(Owner.GetRootComponent());
	Made->SetMobility(EComponentMobility::Movable);
	Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Made->SetGenerateOverlapEvents(false);
	Made->SetCanEverAffectNavigation(false);
	Made->SetCastShadow(false);
	Made->bDisableCollision = true;
	Made->bReceivesDecals = false;
	Made->bAffectDistanceFieldLighting = false;
	Made->bAffectDynamicIndirectLighting = false;
	Made->bVisibleInRayTracing = false;
	return Made;
}

void FInstancePool::SetUp(UInstancedStaticMeshComponent* InMesh, const TCHAR* MeshPath, int32 Count)
{
	Mesh = InMesh;
	if (UStaticMesh* Shape = LoadObject<UStaticMesh>(nullptr, MeshPath)) { Mesh->SetStaticMesh(Shape); }
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, Hordespill::ToonInstancedMaterialPath)) { Mesh->SetMaterial(0, Material); }
	Transforms.Init(InstancePoolPriv::Hidden, Count);
	Data.Init(0.f, Count * Hordespill::ToonCustomDataFloats);
	Mesh->SetNumCustomDataFloats(Hordespill::ToonCustomDataFloats);
	Mesh->AddInstances(Transforms, false, false, false);
}

void FInstancePool::Push(const FVector& Location, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float Glow)
{
	if (Used >= Transforms.Num()) { return; }
	// Grunnformene er 100 cm.
	Transforms[Used] = FTransform(Rotation, Location, Diameter / 100.0);
	float* Values = &Data[Used * Hordespill::ToonCustomDataFloats];
	Values[0] = Color.R;
	Values[1] = Color.G;
	Values[2] = Color.B;
	Values[3] = 0.f;
	Values[4] = Glow;
	++Used;
}

void FInstancePool::Flush()
{
	for (int32 Index = Used; Index < LastUsed; ++Index) { Transforms[Index] = InstancePoolPriv::Hidden; }
	const int32 Changed = FMath::Max(Used, LastUsed);
	LastUsed = Used;
	if (Changed == 0) { return; }
	Mesh->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(Transforms.GetData(), Changed), false, false, true);
	if (Used > 0)
	{
		Mesh->SetCustomData(0, Used - 1, TConstArrayView<float>(Data.GetData(), Used * Hordespill::ToonCustomDataFloats), false);
	}
}
