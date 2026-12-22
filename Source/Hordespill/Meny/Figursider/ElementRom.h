#pragma once

#include "CoreMinimal.h"

/**
 * Element Room: rommet rundt figuren paa Characters, i fargen til elementet hennes, med smaa tegn i luften.
 * Her er formene og fargene som ren logikk. URomScene viser dem i verden.
 * Figuren staar i origo, og kameraet ser langs +X.
 */
namespace ElementRom
{
	/** Trekanter med en farge i hvert hjoerne. Alt i cm. */
	struct FFlate
	{
		TArray<FVector> Places;
		TArray<FLinearColor> Colors;
		TArray<int32> Triangles;

		void Reset();
	};

	/** Et tegn i luften. */
	struct FSvev
	{
		FVector Place = FVector::ZeroVector;
		/** Grader, med klokka. */
		float Angle = 0.f;
		/** Halve hoeyden. 0 naar det er borte. */
		float Size = 0.f;
	};

	inline constexpr int32 NumMotes = 46;
	/** Ingen tegn svever over figuren: naermere enn dette til siden er de alltid bak henne. */
	inline constexpr double ClearWidth = 105.0;

	/** Lyset er 0 naar rommet er moerkt og 1 naar det er tent. Height er cm over gulvet, Side er cm fra midten. */
	HORDESPILL_API FLinearColor GetShade(const FLinearColor& Tint, float Light, double Side, double Height);
	/** Gulv og vegg i ett, uten hjoerne. */
	HORDESPILL_API void BuildSheet(FFlate& Out, const FLinearColor& Tint, float Light);
	/** Skyggen under foettene. Gulvet tar ikke imot lys. */
	HORDESPILL_API void BuildShadow(FFlate& Out, const FLinearColor& Tint, float Light);

	/** En moerk vegg med straaler ut fra midten, til Inspect Weapon. Vender mot kameraet, med midten i origo. */
	HORDESPILL_API void BuildRays(FFlate& Out, const FLinearColor& Tint);

	/** Gloer stiger, regn og kronblad faller, og andre elementer har sin egen maate. Samme tid gir alltid samme sted. */
	HORDESPILL_API FSvev GetMote(const FString& Element, int32 Index, float Time);
	/** Strekene i tegnet, innenfor -1..1. Ukjente elementer faar en liten gnist. */
	HORDESPILL_API const TArray<TArray<FVector2f>>& GetShape(const FString& Element);
	/** Alle tegnene, vendt mot kameraet. Grow 0..1 er hvor store de er, mens elementet byttes. */
	HORDESPILL_API void BuildMotes(FFlate& Out, const FString& Element, const FLinearColor& Tint, float Light, float Grow, float Time);
}
