#pragma once

#include "CoreMinimal.h"

class AActor;
class UInstancedStaticMeshComponent;

/**
 * Fast pool av en grunnform i toonmaterialet, til effekter som bygges paa nytt hver rute.
 * Begin, Push for hver del, og Flush til slutt. Ubrukte har skala 0.
 */
struct FInstancePool
{
	/** Kalles i konstruktoeren til eieren. Uten kollisjon og skygge. */
	static UInstancedStaticMeshComponent* Make(AActor& Owner, const TCHAR* Name);

	/** Kalles i BeginPlay. MeshPath er en av grunnformene i /Engine/BasicShapes. */
	void SetUp(UInstancedStaticMeshComponent* InMesh, const TCHAR* MeshPath, int32 Count);
	/** Det samme naar meshen og materialene alt er satt. */
	void SetUp(UInstancedStaticMeshComponent* InMesh, int32 Count);
	bool IsSetUp() const { return Mesh != nullptr; }
	bool IsFull() const { return Used >= Transforms.Num(); }

	void Begin() { Used = 0; }
	/** Diameter i cm langs lokale akser. Er poolen full, hoppes delen over. */
	void Push(const FVector& Location, const FVector& Diameter, const FQuat& Rotation, const FLinearColor& Color, float Glow);
	/** Som over, for former som har sine egne maal. */
	void Push(const FTransform& Transform, const FLinearColor& Color, float Glow);
	void Flush();

private:
	/** Eies av actoren, som holder den i live. */
	UInstancedStaticMeshComponent* Mesh = nullptr;
	TArray<FTransform> Transforms;
	TArray<float> Data;
	int32 Used = 0;
	int32 LastUsed = 0;
};

/** Farger og vinkler som gaar igjen i effektene til elementene. */
namespace ElementLook
{
	/** Samme rosa og gult som lydringene til Lyric. */
	inline const FColor Pink(0xFF, 0x2E, 0x9A);
	inline const FColor Lemon(0xFF, 0xE8, 0x3C);
	/** Lyst og gult, saa det skiller seg fra gresset. */
	inline const FColor Leaf(0xA8, 0xE0, 0x3C);
	inline const FColor LeafLight(0xE2, 0xF5, 0x7A);
	inline const FColor Coral(0xFF, 0x6F, 0x7D);

	inline const FColor Water(0x1E, 0x8C, 0xFF);
	inline const FColor Foam(0xD2, 0xF6, 0xFF);
	inline const FColor Violet(0x8A, 0x4D, 0xFF);
	inline const FColor PaleGold(0xFF, 0xEE, 0xA8);
	/** Nesten svart, med en lys rand som gjoer den synlig. */
	inline const FColor Void(0x12, 0x0A, 0x2E);
	inline const FColor Rim(0xE6, 0xD8, 0xFF);
	inline const FColor Steel(0xB9, 0xC6, 0xD2);
	inline const FColor Spark(0x1F, 0xE0, 0xC4);
	inline const FColor Ink(0x1C, 0x1A, 0x20);
	inline const FColor Crimson(0xD0, 0x1A, 0x2A);

	inline FVector Around(double Angle, double Radius, double Z) { return FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, Z); }
	/** En kjegle som peker oppover, med toppen Lean radianer bort fra midten i retningen Angle. */
	inline FQuat LeanOut(double Angle, double Lean) { return FQuat(FVector(-FMath::Sin(Angle), FMath::Cos(Angle), 0.0), Lean); }
}
