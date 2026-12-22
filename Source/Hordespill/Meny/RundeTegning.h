#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"

/** Tekst og tegn til skjermene som tegnes rett paa flaten: skjermen under runden og resultatet. */
namespace RundeTegning
{
	enum class EAlign : uint8 { Left, Center, Right };

	/** Det alle delene tegnes med. Maalene er ved 1920 x 1080, og W og H er stoerrelsen etter skalering. */
	struct FPen
	{
		FSlateWindowElementList& Out;
		int32 Layer;
		const FGeometry& Geometry;
		float W;
		float H;
		float Fade;
	};

	/** Bredden, med hoeyden i OutHeight. */
	float Measure(const FString& Line, const FSlateFontInfo& Font, float& OutHeight);
	/** Y er midten av linja. Gir bredden, saa mer tekst kan foelge etter. Moerk tekst paa lys bunn blir uklar med skygge. */
	float Put(const FPen& Pen, const FString& Line, const FSlateFontInfo& Font, float X, float Y, EAlign Align, const FLinearColor& Tint, bool bShadow = true);
	void Stroke(const FPen& Pen, const TArray<FVector2f>& Points, const FLinearColor& Tint, float Thickness);
	/** Navnet paa en tast i en liten ramme, bredere for lange navn. */
	void DrawKey(const FPen& Pen, const FString& Key, const FVector2f& Center);
	/** Evnene (Trail, Burst, Drop, Encore, Overgrowth og Harvest), Skull, Flag, Check, Reroll, Banish, Hold, Bell, Lantern, Chest og angrepene til bossene. Radius er halve hoeyden. Andre navn gir en ruter. */
	void DrawIcon(const FPen& Pen, FName Icon, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness);
}
