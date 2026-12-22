#pragma once

#include "CoreMinimal.h"
#include "RundeDetaljer.h"
#include "Widgets/SCompoundWidget.h"

class AMenyActor;

/** Siden Run Details: karakteren, hoeydepunktene, sammenligningen og kartet for en runde. Aapnes fra resultatet og Run History. */
class SRundeDetaljer : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SRundeDetaljer) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

	/** Index er plassen i FStatBook::Past. */
	static void Open(AMenyActor& Menu, int32 Index);
	/** Den siden som er oppe. */
	static TSharedPtr<SRundeDetaljer> GetShown();
	FName GetCharacter() const { return View.Run.Character; }
	void ShowTab(EDetaljfane Tab) { Choice.Tab = Tab; }

private:
	void Share();

	TWeakObjectPtr<AMenyActor> Owner;
	int32 Index = INDEX_NONE;
	FRundeDetaljer View;
	FDetaljvalg Choice;
};
