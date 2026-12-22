#pragma once

#include "CoreMinimal.h"
#include "HavenSim.h"

/** Modellene fra skogpakken som Haven bygges av. */
enum class EHavenModel : uint8 { Tree, Birch, Bush, Boulder, Stone, FlowerA, FlowerB, FlowerC, Count };

struct FHavenProp
{
	EHavenModel Model = EHavenModel::Stone;
	/** I cm. Kameraet staar paa -X og ser langs +X, og de som er hjemme, staar rundt origo. */
	FVector2f Place = FVector2f(0.f, 0.f);
	float Yaw = 0.f;
	float Scale = 1.f;
};

/** Hvor alt staar i Haven. Ren logikk, saa hagen er den samme hver gang. */
namespace HavenPlan
{
	/** Plassene til dem som er hjemme. Den foerste er i midten. */
	inline constexpr int32 NumSpots = 5;
	HORDESPILL_API FVector2f GetSpot(int32 Spot);
	/** Mot kameraet, og litt inn mot de andre. */
	HORDESPILL_API float GetYaw(const FVector2f& Place);

	/** Hagen blir frodigere for hvert nivaa, og hvert sted som er bygget, har sin plass i den. */
	HORDESPILL_API TArray<FHavenProp> GetProps(int32 Level, const FHavenBook& Book);
	/** Stien til modellen under Meshes i skogpakken. */
	HORDESPILL_API const TCHAR* GetPath(EHavenModel Model);
}
