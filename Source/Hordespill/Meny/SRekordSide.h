#pragma once

#include "CoreMinimal.h"
#include "RekordValg.h"
#include "RekordVisning.h"
#include "RundeHistorie.h"
#include "StatVisning.h"
#include "Widgets/SCompoundWidget.h"

class AFiendeModell;
class AMenyActor;
struct FMenyUtsnitt;

/** Siden Records i hovedmenyen: rekordene, statistikken og Field Guide. Leser tallene en gang, naar den aapnes. */
class SRekordSide : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SRekordSide) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);
	virtual ~SRekordSide() override;
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

	/** Den siden som er oppe. */
	static TSharedPtr<SRekordSide> GetShown();
	FMenyUtsnitt GetView() const;
	void ShowTab(ERekordfane Tab);
	void Mark(int32 Index);

private:
	/** Aapner Characters med figuren som er markert. */
	void ViewCharacter();
	/** Aapner Run Details for runden som er markert. */
	void ViewRun();
	/** Etter hver endring: fienden i Field Guide foelger det som er markert. */
	void SyncModel();
	TSharedRef<SWidget> BuildTab(const TCHAR* Name, ERekordfane Tab);
	/** Usynlige flater over radene og kortene, saa de kan klikkes. */
	TSharedRef<SWidget> BuildAreas(ERekordfane Tab);
	/** Tasthjelpen for en fane. */
	TSharedRef<SWidget> BuildHints(ERekordfane Tab);
	TAttribute<EVisibility> ShownOn(ERekordfane Tab, EVisibility Visible) const;

	TWeakObjectPtr<AMenyActor> Owner;
	TWeakObjectPtr<AFiendeModell> Model;
	FRekordValg Choice;
	FRekordVisning Records;
	FStatVisning Statistics;
	TArray<FHistorierad> History;
};
