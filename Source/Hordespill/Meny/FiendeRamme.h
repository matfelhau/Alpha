#pragma once

#include "CoreMinimal.h"
#include "Figursider/ElementRom.h"

/** Maalene paa fienden og rammen bak den i Field Guide. Bare regning, saa det kan testes uten en verden. */
namespace FiendeRamme
{
	/** Utsnittet i FMenyUtsnitt::Shot: avstand, plass paa skjermen og hoeyde. Beina staar rett over kortene. */
	inline const FVector Shot(800.0, -0.28, 62.0);
	/** Rammen staar saa langt bak fienden at den alltid er foran. */
	inline constexpr double Behind = 140.0;
	/** Midten og radiusen paa skjermen, ved 1920 x 1080. Toppen gaar klar av fanene. */
	inline constexpr float CenterY = 486.f;
	inline constexpr float Radius = 330.f;
	inline constexpr float InnerRadius = 308.f;
	/** Fienden snur seg saa mye fram og tilbake, i grader bort fra kameraet. */
	inline constexpr double Turn = 28.0;
	inline constexpr double Swing = 14.0;
	/** Det meste fienden faar fylle, i verdensmaal. */
	inline constexpr double MaxHeight = 162.0;
	inline constexpr double MaxWidth = 190.0;
	inline constexpr double MaxLength = 250.0;

	/** Piksler ved 1920 x 1080 for hver enhet, saa langt bak fienden. */
	HORDESPILL_API double GetPixels(double Depth);
	/** Bredden paa skjermen naar fienden er snudd slik at den er bredest. */
	HORDESPILL_API double GetWidest(const FVector& Size);
	/** Saa stor som mulig uten aa dekke hele rammen eller gaa gjennom den. */
	HORDESPILL_API double GetScale(const FVector& Size);
	/** Stedet i verdenen som vises paa Pixel, saa langt bak fienden. */
	HORDESPILL_API FVector GetPlace(const FVector2D& Pixel, double Depth);
	/** De to rutene, en tykk og en tynn. */
	HORDESPILL_API void Build(ElementRom::FFlate& Out, const FLinearColor& Tint);
}
