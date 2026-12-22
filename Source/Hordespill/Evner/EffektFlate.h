#pragma once

#include "CoreMinimal.h"

class AActor;
class FEffektMesh;
class UMaterialInterface;
class UProceduralMeshComponent;

/** Viser et FEffektMesh i verden. */
namespace EffektFlate
{
	/** Kalles i konstruktoeren til Owner, etter at RootComponent er satt. */
	UProceduralMeshComponent* Make(AActor& Owner, const FName& Name);
	UMaterialInterface* LoadMaterial();
	/** Der kameraet staar, til FEffektMesh::Begin. */
	FVector GetEye(const UWorld& World);
	/** Etter FEffektMesh::End. Skjult naar det ikke er noe i den. */
	void Show(UProceduralMeshComponent& Mesh, const FEffektMesh& Form, UMaterialInterface* Material);
}
