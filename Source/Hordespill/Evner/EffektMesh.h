#pragma once

#include "CoreMinimal.h"

/**
 * Tegner flate former mot kameraet, som strimler med to punkter per rad. Alt bygges paa nytt hver rute i et fast antall rader,
 * saa trekantene er alltid de samme og bare punktene endres. Fargene er slik M_ToonVertex vil ha dem: rene og uten skygge.
 */
class HORDESPILL_API FEffektMesh
{
public:
	/** Streker rundt formene vokser saa mye, i cm. */
	static constexpr double Outline = 2.2;

	explicit FEffektMesh(int32 InMaxRows) : MaxRows(InMaxRows) {}

	void Begin(const FVector& InCamera);
	/** Fyller resten av radene, saa antallet punkter er fast. */
	void End();

	/** Mot kameraet fra et sted. Lift lar et lag ligge utenpaa et annet. */
	FVector Toward(const FVector& Place, double Lift) const { return (Camera - Place).GetSafeNormal() * Lift; }

	/** Et baand langs punktene, vendt mot kameraet. Widths er halve bredden i hvert punkt. */
	void Ribbon(const FVector* Path, const double* Widths, int32 Count, const FColor& Color, double Lift, double Grow = 0.0);
	/** En flate mellom to kanter. */
	void Sheet(const FVector* Left, const FVector* Right, int32 Count, const FColor& Color, double Lift, double Grow = 0.0);
	/** En stolpe med runde ender, fra spiss til spiss. */
	void Pill(const FVector& Foot, const FVector& Top, double HalfWide, const FColor& Low, const FColor& High, double Lift, double Grow = 0.0);
	/** En rund skive mot kameraet. */
	void Disc(const FVector& Center, double Radius, const FColor& Color, double Lift, int32 Count = 8);

	/** sRGB, slik fargene er skrevet, til punktfargen i M_ToonVertex. */
	static FColor Paint(const FColor& Color);

	int32 GetMaxRows() const { return MaxRows; }
	int32 GetUsedRows() const { return UsedRows; }
	bool HasShapes() const { return Places.Num() > 0; }
	/** Gjelder etter End. */
	bool IsEmpty() const { return UsedRows == 0; }
	const TArray<FVector>& GetPlaces() const { return Places; }
	const TArray<FColor>& GetColors() const { return Colors; }
	/** Trekantene for alle radene. Trengs bare en gang. */
	static void FillTriangles(int32 Rows, TArray<int32>& Out);
	/** Bare trekantene som synes. Til en form som lages en gang og brukes som instanser, se FFormPool. Gjelder etter End. */
	void FillShown(TArray<int32>& Out) const;

private:
	bool HasRoom(int32 Rows) const { return Places.Num() / 2 + Rows + 2 <= MaxRows; }
	void Row(const FVector& Left, const FVector& Right, const FColor& Color);
	/** En rad uten bredde foer og etter hver strimmel, saa de ikke henger sammen. */
	void Pinch(const FVector& Left, const FVector& Right, const FColor& Color) { const FVector Middle = (Left + Right) * 0.5; Row(Middle, Middle, Color); }

	FVector Camera = FVector(0.0, 0.0, 1.0);
	TArray<FVector> Places;
	TArray<FColor> Colors;
	int32 MaxRows = 0;
	int32 UsedRows = 0;
};
