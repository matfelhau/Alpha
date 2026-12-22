#pragma once

#include "CoreMinimal.h"

class FSlateWindowElementList;
struct FGeometry;

/** Naerbildene av figurene, i ruter. De ligger i Content/Figur/Portrett/<id>.png, utenfor git som modellene. */
namespace Portrett
{
	/** Tegner bildet. Bright er 1 for vanlig lys, og Fade hvor synlig det er. false naar bildet mangler, eller med -HordeReserve, og da tegnes ingenting. */
	bool Draw(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, FName Figure, const FVector2f& Center, float Radius, float Bright, float Fade);
}
