#pragma once

#include "CoreMinimal.h"
#include "MenyInnstillinger.h"
#include "MenyTaster.h"
#include "Widgets/SCompoundWidget.h"

class AMenyActor;
class SBox;

/** Settings: fire faner, og en forhaandsvisning av det som gjelder skjermen under runden. Verdiene eies av AMenyActor. */
class SInnstillingSide : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SInnstillingSide) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);

	/** Kalles fra SMenyRot::Refresh, ogsaa naar siden ikke vises. */
	void Refresh(bool bOpen);
	/** true naar tasten er brukt. Resten gaar til menyen, som Esc. */
	bool HandleKey(const FKeyEvent& Event);

private:
	EMenyinnstillingsfane GetTab() const;
	/** Raden som er markert. Count naar siden ikke er oppe. */
	EMenyinnstilling GetRow() const;
	TSharedRef<SWidget> BuildTabs();
	TSharedRef<SWidget> BuildRows();
	/** Navnet til venstre, som markeres med taster og mus, og Control til hoeyre. */
	TSharedRef<SWidget> BuildRow(int32 Index, const FString& Name, const TSharedRef<SWidget>& Control);
	TSharedRef<SWidget> BuildValue(EMenyinnstilling Row, int32 Index);
	/** Tastene til en rad, for tastatur og kontroller. */
	TSharedRef<SWidget> BuildKeys(EMenyinnstilling Row, int32 Index);
	TSharedRef<SWidget> BuildKey(EMenytast Action, bool bForPad, int32 Index);
	TSharedRef<SWidget> BuildHints();
	/** Det som staar under radene: forklaringen, eller hva den venter paa. */
	FString GetNote() const;
	/** Venter paa en tast for hver av disse, i rekkefoelge. */
	void Listen(const TArray<EMenytast>& Actions, bool bForPad);
	void ResetKeys();
	/** Handlingene en rad i Controls bestaar av. */
	static TArray<EMenytast> GetActions(EMenyinnstilling Row);

	TWeakObjectPtr<AMenyActor> Owner;
	TSharedPtr<SBox> Content;
	TSharedPtr<SBox> Hints;
	TSharedPtr<SBox> Preview;
	EMenyinnstillingsfane ContentTab = EMenyinnstillingsfane::Count;
	/** Kolonnen som er valgt i Controls. */
	bool bPad = false;
	TArray<EMenytast> Waiting;
	/** Den siste tasten kunne ikke brukes. */
	bool bRefused = false;
};
