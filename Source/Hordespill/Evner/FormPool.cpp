#include "FormPool.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "EffektMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace FormPoolPriv
{
	const FTransform Hidden(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);

	UStaticMesh* Build(UObject* Owner, const FEffektMesh& Shape, UMaterialInterface* Material)
	{
		TArray<int32> Corners;
		Shape.FillShown(Corners);

		FMeshDescription Description;
		FStaticMeshAttributes Attributes(Description);
		Attributes.Register();
		TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
		TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
		TVertexInstanceAttributesRef<FVector3f> Tangents = Attributes.GetVertexInstanceTangents();
		TVertexInstanceAttributesRef<float> Signs = Attributes.GetVertexInstanceBinormalSigns();
		TVertexInstanceAttributesRef<FVector4f> Colors = Attributes.GetVertexInstanceColors();
		const FPolygonGroupID Group = Description.CreatePolygonGroup();
		Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Form");

		const TArray<FVector>& Places = Shape.GetPlaces();
		TArray<FVertexID> Vertices;
		Vertices.Reserve(2 * Shape.GetUsedRows());
		for (int32 Index = 0; Index < 2 * Shape.GetUsedRows(); ++Index)
		{
			const FVertexID Vertex = Description.CreateVertex();
			Positions[Vertex] = FVector3f(Places[Index]);
			Vertices.Add(Vertex);
		}
		for (int32 Index = 0; Index < Corners.Num(); Index += 3)
		{
			TArray<FVertexInstanceID, TInlineAllocator<3>> Triangle;
			for (int32 Corner = 0; Corner < 3; ++Corner)
			{
				const int32 Place = Corners[Index + Corner];
				const FVertexInstanceID Instance = Description.CreateVertexInstance(Vertices[Place]);
				Normals[Instance] = FVector3f(0.f, 0.f, 1.f);
				Tangents[Instance] = FVector3f(1.f, 0.f, 0.f);
				Signs[Instance] = 1.f;
				// Meshen lagrer fargen som sRGB. Omregnet slik kommer de samme tallene ut igjen i M_ToonVertex.
				Colors[Instance] = FVector4f(FLinearColor(Shape.GetColors()[Place]));
				Triangle.Add(Instance);
			}
			Description.CreateTriangle(Group, Triangle);
		}

		UStaticMesh* Made = NewObject<UStaticMesh>(Owner, NAME_None, RF_Transient);
		Made->GetStaticMaterials().Add(FStaticMaterial(Material, TEXT("Form"), TEXT("Form")));
		UStaticMesh::FBuildMeshDescriptionsParams Params;
		Params.bFastBuild = true;
		Params.bMarkPackageDirty = false;
		Params.bBuildSimpleCollision = false;
		Params.bCommitMeshDescription = false;
		TArray<const FMeshDescription*> Descriptions = { &Description };
		Made->BuildFromMeshDescriptions(Descriptions, Params);
		return Made;
	}
}

void FFormPool::SetUp(UInstancedStaticMeshComponent* InMesh, const FEffektMesh& Shape, int32 Count)
{
	Mesh = InMesh;
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materialer/M_ToonVertex.M_ToonVertex"));
	Mesh->SetStaticMesh(FormPoolPriv::Build(Mesh, Shape, Material));
	if (Material) { Mesh->SetMaterial(0, Material); }
	Mesh->SetRenderCustomDepth(true);
	Transforms.Init(FormPoolPriv::Hidden, Count);
	Mesh->AddInstances(Transforms, false, false, false);
}

void FFormPool::Push(const FTransform& Place)
{
	if (Used < Transforms.Num()) { Transforms[Used++] = Place; }
}

void FFormPool::Flush()
{
	if (!Mesh) { return; }
	for (int32 Index = Used; Index < LastUsed; ++Index) { Transforms[Index] = FormPoolPriv::Hidden; }
	const int32 Changed = FMath::Max(Used, LastUsed);
	LastUsed = Used;
	if (Changed == 0) { return; }
	Mesh->BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(Transforms.GetData(), Changed), false, false, true);
}
