#pragma once

#include "CoreMinimal.h"
#include "BildeUtklipp.h"
#include "RundeDetaljer.h"
#include "Widgets/SCompoundWidget.h"

class AMenyActor;

/** Siden Share: et kort med runden og figuren, som kan kopieres eller lagres som bilde. Det staar ingenting om spilleren paa det. */
class SDelekort : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SDelekort) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);
	virtual ~SDelekort() override;
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

	/** Index er plassen i FStatBook::Past. */
	static void Open(AMenyActor& Menu, int32 Index);
	static TSharedPtr<SDelekort> GetShown();
	FName GetCharacter() const { return View.Run.Character; }

private:
	enum class EGoal : uint8 { None, Copy, Save };

	/** Tar bilde av skjermen i neste rute. */
	void Capture(EGoal Wanted);
	void OnCaptured(int32 Width, int32 Height, const TArray<FColor>& Pixels);
	void StopListening();

	TWeakObjectPtr<AMenyActor> Owner;
	FRundeDetaljer View;
	/** Ligger akkurat over kortet, saa plassen paa skjermen kan leses. */
	TSharedPtr<SWidget> Card;
	FDelegateHandle Listening;
	EGoal Goal = EGoal::None;
	int32 Marked = 0;
	FString Message;
};
