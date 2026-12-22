#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"

class AMenyActor;
class STextBlock;
class SWidget;

/** Byggeklossene menysidene deler, saa en ny side ser ut som de andre. Farger og skrift ligger i MenyStil. */
namespace MenyDeler
{
	FText T(const FString& Line);
	TSharedRef<STextBlock> Text(const FString& Line, const FSlateFontInfo& Font, const FLinearColor& Tint);
	/** Tynn gyllen strek med en ruter. Midtstilt toner begge ender ut. */
	TSharedRef<SWidget> Rule(float Width, bool bCentered);
	/** Moerkt sloer fra venstre, hoeyre, bunn og topp, saa teksten kan leses uten at bildet dekkes av en boks. */
	TSharedRef<SWidget> Veil(float Left, float Right, float Bottom, float Everywhere, float Top = 0.f);
	/** Nesten tett bak tekst som staar til venstre, saa figurene bak ikke gjoer den vanskelig aa lese. */
	TSharedRef<SWidget> ReadingVeil();
	/** Tasthjelp: tasten i gull og hva den gjoer. */
	TSharedRef<SWidget> Hint(const TCHAR* Key, const TCHAR* Meaning);
	/** Navnet paa en fane, som lyser naar den vises og kan klikkes. */
	TSharedRef<SWidget> TabLabel(const FString& Name, TFunction<bool()> IsShown, TFunction<void()> OnPress);
	/** Innhold som kan klikkes. */
	TSharedRef<SWidget> Clickable(const TSharedRef<SWidget>& Content, TFunction<void()> OnPress);

	struct FHint
	{
		const TCHAR* Key;
		const TCHAR* Meaning;
	};
	/** En hel side med overskrift, innhold og tasthjelp, som Updates. Esc kan ogsaa klikkes. Innholdet faar ca. 740 i hoeyden. */
	TSharedRef<SWidget> Frame(AMenyActor& Menu, const FString& Title, const TSharedRef<SWidget>& Content, const TArray<FHint>& Hints = {});
}
