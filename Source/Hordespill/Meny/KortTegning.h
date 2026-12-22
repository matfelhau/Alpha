#pragma once

#include "CoreMinimal.h"

struct FMenyKort;
class FKortOeyeblikk;
struct FFusionPath;
enum class EHordeFusion : uint8;
enum class EHordeHold : uint8;
namespace RundeTegning { struct FPen; }

/** Det som tegnes rundt kortene. Alle maal er ved 1920 x 1080. */
namespace KortTegning
{
	/** Hele skjermen naar en powerup har naadd toppen. */
	void DrawMaxed(const RundeTegning::FPen& Pen, const FMenyKort& Card, const FKortOeyeblikk& Moment);
	/** Tegnet paa kortet i ruteren sin: powerup, element, naerbilde eller to elementer. */
	void DrawCardIcon(const RundeTegning::FPen& Pen, const FMenyKort& Card, const FVector2f& Center, float Radius);
	/** Straalene bak kortet med 5 stjerner. Flaten er like stor som kortet. */
	void DrawRevealRays(const RundeTegning::FPen& Pen, const FKortOeyeblikk& Moment);
	/** De fem stjernene under kortet, en etter en. */
	void DrawRevealStars(const RundeTegning::FPen& Pen, const FKortOeyeblikk& Moment);
	/** Tegnene til Fusion og vaapentypene, uten ruter. Radius er halve hoeyden. */
	void DrawFusion(const RundeTegning::FPen& Pen, EHordeFusion Fusion, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness);
	/** Fargen til elementet figuren med denne Fusion begynner med. */
	FLinearColor GetFusionTint(EHordeFusion Fusion);
	void DrawWeapon(const RundeTegning::FPen& Pen, EHordeHold Kind, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness);
	/** Ruten som viser hva som mangler til Fusion. 460 bred og 116 hoey, med hjoernet oppe til venstre i Place. */
	void DrawFusionPath(const RundeTegning::FPen& Pen, const FFusionPath& Path, FName Icon, const FString& Powerup, EHordeHold Weapon, const FVector2f& Place, float Time);
	/** Angrepet sett ovenfra, slik det er naa eller med Fusion. Gaar i ring, Time er sekunder. */
	void DrawPreview(const RundeTegning::FPen& Pen, EHordeFusion Fusion, bool bFused, const FVector2f& Center, float Radius, float Time);
}
