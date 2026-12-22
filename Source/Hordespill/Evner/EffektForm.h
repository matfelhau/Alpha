#pragma once

#include "CoreMinimal.h"

class FEffektMesh;
enum class EHordeEffect : uint8;
struct FMeadowFlame;
struct FTrailPoint;

/** Formene i Trail og Burst for Fire, Sound og Bloom. Bare utseende: hvor de treffer, og hvor hardt, staar i AbilitySim.h og FHordeSim. */
namespace EffektForm
{
	/** Plass til det stoerste av dem. I sporet kan to ligge samtidig. */
	inline constexpr int32 TrailRows = 9000;
	inline constexpr int32 BurstRows = 5000;
	inline constexpr int32 FrontRows = 6600;
	/** Saa mange flammer er det plass til i FrontRows. */
	inline constexpr int32 MaxFront = 150;
	/** Skaden er gjort i det Burst starter. Formen staar litt lenger enn den gamle ringen, saa man rekker aa se den. */
	inline constexpr float BurstTime = 0.6f;

	/** Elementene som ikke er med, tegnes med kuler og kjegler i AAbilityManager. */
	HORDESPILL_API bool HasTrail(EHordeEffect Effect);
	HORDESPILL_API bool HasBurst(EHordeEffect Effect);

	/** Scale er bredden mot vanlig, og Life er hvor lenge et punkt varer. */
	HORDESPILL_API void DrawTrail(FEffektMesh& Mesh, EHordeEffect Effect, const TArray<FTrailPoint>& Points, float Life, float Scale, float Clock);
	/** Radius er rekkevidden til skaden, og Age er sekunder siden den. */
	HORDESPILL_API void DrawBurst(FEffektMesh& Mesh, EHordeEffect Effect, const FVector2f& Center, float Radius, float Age, float Clock);
	/** Ilden i gresset, med samme flammer som i Trail. */
	HORDESPILL_API void DrawFront(FEffektMesh& Mesh, const TArray<FMeadowFlame>& Flames, float Clock);
}
