#pragma once

#include "CoreMinimal.h"
#include "../RundeTegning.h"

/** Utseendet paa Characters: raden for hver figur til venstre, og linjene i feltet til hoeyre. Maalene er ved 1920 x 1080. */
namespace FigurListe
{
	/** Hvor listen begynner, og hvor den maa slutte for ikke aa naa tastene nederst. */
	inline constexpr float ListTop = 232.f;
	inline constexpr float ListEnd = 990.f;
	inline constexpr float ListWidth = 500.f;
	/** Bredden paa feltet til hoeyre. */
	inline constexpr float Width = 560.f;
	inline constexpr float NameHeight = 104.f;
	inline constexpr float FactHeight = 54.f;
	/** Bredden paa overskriften foran elementene, naar de er faa nok til aa staa ved siden av. */
	inline constexpr float LabelWidth = 124.f;

	/** Radene blir lavere naar det blir mange figurer, saa alle faar plass. */
	struct FRow
	{
		float Height;
		/** Avstanden ned til neste rad kommer i tillegg til Height. */
		float Gap;
		float Name;
		float Status;
		/** Halve bredden paa ruteren med elementet. */
		float Sign;
	};
	FRow GetRow(int32 Count);

	struct FCell
	{
		float Width;
		float Height;
		float Sign;
		float Text;
		/** Overskriften staar til venstre for elementene, ikke over. */
		bool bLabelBeside;
	};
	FCell GetCell(int32 Count);

	/** Skriften paa navnet, liten nok til at hele navnet faar plass i feltet. */
	float GetNameSize(const FString& Name);

	/** Tettest bak teksten. Midten og kantene er lettere, saa enga synes. */
	void DrawVeil(const RundeTegning::FPen& Pen);
	void DrawName(const RundeTegning::FPen& Pen, const FString& Name);
	/** Element er tomt for en figur som ikke er bestemt. Marked 0..1 er hvor markert raden er. */
	void DrawFigure(const RundeTegning::FPen& Pen, const FRow& Row, const FString& Name, const FString& Status, const FString& Element, const FLinearColor& Tint, float Marked);
	void DrawElementCell(const RundeTegning::FPen& Pen, const FCell& Cell, const FString& Element, const FLinearColor& Tint, bool bCurrent);
	/** En linje med tekst til venstre, tekst til hoeyre og en tynn strek under. */
	void DrawFact(const RundeTegning::FPen& Pen, const FString& Label, const FString& Value, const FLinearColor& Tint);
	/** Ready er false for en evne som ikke er ferdig, og da staar Note til hoeyre. */
	void DrawAbility(const RundeTegning::FPen& Pen, const FString& Name, const FString& Note, bool bReady);
}
