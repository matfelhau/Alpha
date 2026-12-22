#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "RundeTegning.h"

class AMenyActor;
class SWidget;
struct FSlateBrush;

/** Ikoner, tall og beskjeder om det spilleren eier. Tallene leses hver rute. */
namespace ValutaDeler
{
	/** Bilde fra Content/Meny/Ikoner, uten endelse. Behold pekeren saa lenge bildet tegnes. */
	TSharedRef<FSlateBrush> GetBrush(const FString& File);
	TSharedRef<SWidget> Icon(const FString& File, float Size);
	TSharedRef<SWidget> Amount(const FSlateFontInfo& Font, TFunction<FString()> Value);
	/** Starlight og Moonglass, med beskjed under hvis de ikke ble lagret. */
	TSharedRef<SWidget> Balance(AMenyActor& Menu, bool bNames);
	/** Det spilleren sparer til, og hvor mange runder det er igjen. Y er overkanten, og hoeyden er 90. */
	void DrawSaving(const RundeTegning::FPen& Pen, const AMenyActor* Menu, float X, float Y, float Width);
	/** Synlig bare naar siste lagring ikke gikk. */
	TSharedRef<SWidget> SaveWarning(AMenyActor& Menu);
}
