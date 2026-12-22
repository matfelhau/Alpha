#pragma once

#include "CoreMinimal.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"

struct FSlateBrush;

/** Kortene og ruterne bak varene i shoppen. Alle maal er ved 1920 x 1080. */
namespace VareTegning
{
	/** Fargen kortet og ruteren faar av varen. */
	FLinearColor GetWarm();
	FLinearColor GetFire();
	FLinearColor GetShard();
	FLinearColor GetMoon();

	/** Tett bakgrunn med fargen fra toppen, og en ramme. Bruker tre lag. */
	void DrawFrame(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Place, const FVector2f& Size, const FLinearColor& Tint, float Strength, const FLinearColor& Line, float Thickness, float Fade);
	/** Mykt lys rundt et kort. Tegnes under kortet. */
	void DrawHalo(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Place, const FVector2f& Size, const FLinearColor& Tint);
	/** Ruteren bak et bilde. Bruker to lag. */
	void DrawMotif(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Fade);
	void DrawPicture(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FSlateBrush& Brush, const FVector2f& Center, float Size, const FLinearColor& Tint);

	/** Ruterne i en pakke med Moonglass. */
	struct FMoons
	{
		TArray<FVector2f> Centers;
		float Radius = 0.f;
	};
	/** En til fire ruter som ligger kant i kant, med midten i Center. */
	FMoons GetMoons(int32 Count, const FVector2f& Center);

	struct FPrice
	{
		FVector2f Place;
		FVector2f Size;
	};
	/** Stripen med prisen paa et kort. Glow 0..1 er hvor markert varen er. */
	FPrice GetPrice(const FVector2f& Card, float Glow);
}
