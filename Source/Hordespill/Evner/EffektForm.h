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
	inline constexpr int32 BurstRows = 6500;
	inline constexpr int32 FrontRows = 6600;
	/** Saa mange flammer er det plass til i FrontRows. */
	inline constexpr int32 MaxFront = 150;
	/** Skaden er gjort i det Burst starter. Formen staar litt lenger enn den gamle ringen, saa man rekker aa se den. */
	inline constexpr float BurstTime = 0.6f;

	/** Elementene som ikke er med, tegnes med kuler og kjegler i AAbilityManager. */
	HORDESPILL_API bool HasTrail(EHordeEffect Effect);
	HORDESPILL_API bool HasBurst(EHordeEffect Effect);

	/** Scale er bredden mot vanlig, og Life er hvor lenge et punkt varer. Embers er det som har brent ut: der er det bare gloer, og ingen flammer. */
	HORDESPILL_API void DrawTrail(FEffektMesh& Mesh, EHordeEffect Effect, const TArray<FTrailPoint>& Points, const TArray<FTrailPoint>& Embers, float Life, float Scale, float Clock);
	/** Radius er rekkevidden til skaden, og Age er sekunder siden den. */
	HORDESPILL_API void DrawBurst(FEffektMesh& Mesh, EHordeEffect Effect, const FVector2f& Center, float Radius, float Age, float Clock);
	/** Ilden i gresset, med samme flammer som i Trail. */
	HORDESPILL_API void DrawFront(FEffektMesh& Mesh, const TArray<FMeadowFlame>& Flames, float Clock);


	// --- Former som lages en gang og brukes som instanser, se FFormPool ---

	/** Ildkula: en flate med X i fartsretningen og Z mot kameraet. Bildene vises etter hverandre, saa halen flakker. */
	inline constexpr int32 CometRows = 700;
	inline constexpr int32 CometFrames = 4;
	inline constexpr double CometRadius = 32.0;
	HORDESPILL_API void DrawComet(FEffektMesh& Mesh, int32 Frame);

	/** Rooted: ranker og en blomst rundt beina, sett fra kameraet i runden. De store faar en ranke og en blomst til. */
	inline constexpr int32 RootRows = 1100;
	inline constexpr double SmallRootRadius = 42.0;
	inline constexpr double LargeRootRadius = 90.0;
	HORDESPILL_API void DrawRoots(FEffektMesh& Mesh, bool bLarge);

	/** Resonance: en flat ring paa bakken med stolper som peker innover. Den blir tynnere for hvert bilde. */
	inline constexpr int32 WaveRows = 1500;
	inline constexpr int32 WaveFrames = 4;
	inline constexpr double WaveRadius = 240.0;
	HORDESPILL_API void DrawShockwave(FEffektMesh& Mesh, int32 Frame);
}
