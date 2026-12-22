#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Layout/Geometry.h"
#include "Misc/Attribute.h"
#include "Rendering/DrawElements.h"

/** Farger, skrift og smaa tegninger som alle menyskjermene deler. Alle maal er ved 1920 x 1080. */
namespace MenyStil
{
	FLinearColor Ink(float Alpha = 1.f);
	FLinearColor Cream(float Alpha = 1.f);
	FLinearColor Gold(float Alpha = 1.f);

	/** Marcellus til overskrifter. Spacing er 1/1000 av skriftstoerrelsen. */
	FSlateFontInfo Heading(float Size, int32 Spacing = 40);
	enum class EWeight : uint8 { Regular, Medium, SemiBold };
	FSlateFontInfo Body(float Size, EWeight Weight = EWeight::Regular, int32 Spacing = 0);

	/** Valget i Settings. Gjelder teksten i menyene og paa kortene, ikke skjermen under runden. */
	void SetTextScale(float Scale);
	/** Skriften i den valgte stoerrelsen. Overskrifter er store nok fra foer. */
	TAttribute<FSlateFontInfo> Scaled(const FSlateFontInfo& Font);

	/** Fargeovergang mellom to kanter av en rute. bAcross = fra venstre til hoeyre. */
	void DrawGradient(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Offset, const FVector2f& Size, const FLinearColor& From, const FLinearColor& To, bool bAcross);
	void DrawBox(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Offset, const FVector2f& Size, const FLinearColor& Tint);
	/** Fylt ruter med midtpunkt i Center. Radius er fra midten til spissen. */
	void DrawDiamond(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius, const FLinearColor& Tint);
	void DrawDiamondLine(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness);
	/** Bakgrunn og ramme paa et kort. Glow 0..1 er hvor markert det er. Bruker fire lag. */
	void DrawCard(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Size, float Glow, float Fade, bool bDiamonds = true);
	/** Pil mot hoeyre. */
	void DrawArrow(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Start, float Length, const FLinearColor& Tint);
	/** Tegnet for et element (Fire, Sound, Bloom, Water, Time, Gravity, Magnetism, Ink), i en ruter. */
	void DrawElement(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius, const FString& Element, const FLinearColor& Tint);
	/** Fylt stjerne. Radius er fra midten til spissen. */
	void DrawStar(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius, const FLinearColor& Tint);
	/** Lysstraaler ut fra Center. Turn dreier dem, i radianer. */
	void DrawRays(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Length, float Turn, const FLinearColor& Tint);
	/** Fargen til 3, 4 og 5 stjerner: blaa, lilla og gull. */
	FLinearColor Rarity(int32 Stars, float Alpha = 1.f);
	/** Tegnet for en oppgradering, i en ruter. Ukjente navn faar en liten ruter. Full (0..1) fyller den med gull: powerupen er paa topp. */
	void DrawUpgrade(FSlateWindowElementList& Out, int32 Layer, const FGeometry& Geometry, const FVector2f& Center, float Radius, FName Icon, const FLinearColor& Tint, float Full = 0.f);
}
