#pragma once

#include "CoreMinimal.h"
#include "../MenyStil.h"
#include "../RundeTegning.h"

struct FSlateBrush;

/** Delene sidene rundt figurene er satt sammen av, i samme stil som resten av menyene. */
namespace SideTegning
{
	using RundeTegning::EAlign;
	using RundeTegning::FPen;

	/** Samme flate, lenger opp. En rute bruker inntil fem lag. */
	FPen Above(const FPen& Pen, int32 Layers);

	/** Overskrift med gyllen strek. Tint er rutenes farge. */
	void DrawTitle(const FPen& Pen, const FString& Title, const FLinearColor& Tint);
	/** Moerk rute med ramme. Glow 0..1 er hvor markert den er. */
	void DrawPanel(const FPen& Pen, const FVector2f& Place, const FVector2f& Size, float Glow, const FLinearColor& Tint);
	void DrawFrame(const FPen& Pen, const FVector2f& Place, const FVector2f& Size, float Thickness, const FLinearColor& Tint);
	/** Fylt knapp med midtstilt tekst. */
	void DrawButton(const FPen& Pen, const FString& Label, const FVector2f& Place, const FVector2f& Size, float FontSize, bool bHot);
	void DrawBar(const FPen& Pen, const FVector2f& Place, const FVector2f& Size, float Share, const FLinearColor& Tint);
	/** Tekst over flere linjer. Y er midten av den foerste. Gir antall linjer. */
	int32 PutLines(const FPen& Pen, const FString& Text, const FSlateFontInfo& Font, float X, float Y, float Width, float Step, EAlign Align, const FLinearColor& Tint, bool bShadow = true);
	/** Taster og hva de gjoer, nederst til venstre: { "Esc", "Back", ... }. */
	void DrawKeys(const FPen& Pen, const TArray<FString>& KeysAndMeanings);

	/** Lock, Heart, None, Plus, Arc, Chord, Power og tegnene i SFigurrad, ellers det RundeTegning kan. */
	void DrawMark(const FPen& Pen, FName Icon, const FVector2f& Center, float Radius, const FLinearColor& Tint, float Thickness);
	/** Tegnet til en evne i figurlisten. */
	FName GetAbilityIcon(FName Ability);
	/** Tegn i en ruter. */
	void DrawSign(const FPen& Pen, FName Icon, const FVector2f& Center, float Radius, const FLinearColor& Tint, bool bFilled = false);
	/** Elementet til en figur i en ruter, fylt med farge naar det er valgt. */
	void DrawElementSign(const FPen& Pen, const FString& Element, const FVector2f& Center, float Radius, const FLinearColor& Tint, bool bFilled = false);
	/** Det Draw tegner utenfor ruten, vises ikke. */
	void DrawInside(const FPen& Pen, const FVector2f& Place, const FVector2f& Size, TFunctionRef<void()> Draw);
	/** Lyskiler ut fra midten som toner bort. Turn er i radianer. */
	void DrawWedges(const FPen& Pen, const FVector2f& Center, float Reach, float Turn, const FLinearColor& Tint);
	/** Lys som toner ut mot kanten. */
	void DrawGlow(const FPen& Pen, const FVector2f& Center, const FVector2f& Radius, const FLinearColor& Tint);
	/** Fylt flate med rette kanter, uten hull og innhukk. En farge i hvert hjoerne. */
	void DrawShape(const FPen& Pen, const TArray<FVector2f>& Corners, const TArray<FLinearColor>& Tints);
	void DrawEllipse(const FPen& Pen, const FVector2f& Center, const FVector2f& Radius, const FLinearColor& Tint, float Thickness);

	/** Bildet fyller ruten og beskjaeres ved Focus (0..1). Dim under 1 gjoer det moerkt, og 0 gir en silhuett. */
	void DrawPicture(const FPen& Pen, const FSlateBrush& Picture, const FVector2f& Place, const FVector2f& Size, const FVector2f& Focus, float Dim = 1.f, float Alpha = 1.f);
	/** Hele bildet, saa stort det kan bli uten aa beskjaeres. */
	void DrawWhole(const FPen& Pen, const FSlateBrush& Picture, const FVector2f& Center, const FVector2f& Most, float Dim = 1.f, float Alpha = 1.f);
	/** Den delen av bildet som ligger innenfor de fire hjoernene, gitt med klokka. Bildet staar i Place med stoerrelsen Size. Uten Picture blir det en ren flate. */
	void DrawSlice(const FPen& Pen, const FSlateBrush* Picture, const FVector2f& Place, const FVector2f& Size, const TArray<FVector2f>& Corners, const TArray<FLinearColor>& Tints);
	/** Hele bildet strukket mellom fire hjoerner: oeverst til venstre, og saa med klokka. */
	void DrawPlaced(const FPen& Pen, const FSlateBrush& Picture, const TArray<FVector2f>& Corners);
	void DrawPictureDiamond(const FPen& Pen, const FSlateBrush& Picture, const FVector2f& Center, float Radius, const FVector2f& Focus, float Zoom);
	/** Ett bilde fra et ark med Columns x Rows like store ruter. */
	void DrawCell(const FPen& Pen, const FSlateBrush& Sheet, int32 Cell, int32 Columns, int32 Rows, const FVector2f& Place, const FVector2f& Size);
}

/**
 * Bildene sidene bruker: tegninger av figurene og bilder av vaapnene. De ligger i Content/Meny/Bilder paa PC-en og utenfor git.
 * Mangler et bilde, eller kjoeres spillet med -HordeReserve, er svaret null, og siden tegner et tegn i stedet.
 */
namespace SideBilder
{
	/** Bildet av ansiktet. bLarge er til hele hoeyden paa skjermen. */
	const FSlateBrush* FindPortrait(FName Figure, bool bLarge = false);
	const FSlateBrush* FindWeapon(FName Weapon);
	/** Navnet er det fienden er lagret under. */
	const FSlateBrush* FindEnemy(FName Enemy);
	const FSlateBrush* FindPose(FName Figure, int32 Pose);
	/** Bossen i Trophy Hall, uten bakgrunn. Boss er navnet den er lagret under. */
	const FSlateBrush* FindTrophy(FName Boss);
	/** Den aapne kisten fra bossen, og steinene oppi den i fargen til Stars (3 til 5). */
	const FSlateBrush* FindChest();
	const FSlateBrush* FindChestGems(int32 Stars);
	/** Bildet som fyller hele siden. */
	const FSlateBrush* FindBackdrop(FName Name);
	/** Hele figuren uten bakgrunn, til forsiden. */
	const FSlateBrush* FindCutout(FName Figure);
	/** Evnen i bruk i spillet, som et kvadrat. */
	const FSlateBrush* FindPlay(FName Ability, const FString& Element);
	/** Filmen av en evne, som et ark med ruter. */
	const FSlateBrush* FindFilm(FName Ability, const FString& Element);
}
