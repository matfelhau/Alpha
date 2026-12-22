#pragma once

#include "CoreMinimal.h"

class FEffektMesh;
class UInstancedStaticMeshComponent;

/**
 * Fast pool av en form fra FEffektMesh, tegnet som instanser. Formen bygges en gang, saa bare plassene flyttes over hver rute.
 * Komponenten lages med FInstancePool::Make. Begin, Push for hver, og Flush til slutt.
 */
struct FFormPool
{
	/** Kalles i BeginPlay, etter Shape.End(). */
	void SetUp(UInstancedStaticMeshComponent* InMesh, const FEffektMesh& Shape, int32 Count);

	void Begin() { Used = 0; }
	/** Er poolen full, hoppes den over. */
	void Push(const FTransform& Place);
	void Flush();

private:
	/** Eies av actoren, som holder den i live. */
	UInstancedStaticMeshComponent* Mesh = nullptr;
	TArray<FTransform> Transforms;
	int32 Used = 0;
	int32 LastUsed = 0;
};
