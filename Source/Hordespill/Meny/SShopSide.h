#pragma once

#include "CoreMinimal.h"
#include "../Shop/ShopFlyt.h"
#include "Widgets/SCompoundWidget.h"

class AMenyActor;
struct FWallet;

/** Shoppen: varene for Starlight, og vekslingen fra Moonglass. Starter alltid paa Supplies. */
class SShopSide : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SShopSide) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

	FShopFlyt& GetFlow() { return Flow; }
	/** Kjoeper den markerte varen, eller veksler det som er valgt. */
	void Confirm();
	void SetExchangePercent(int32 Percent);

private:
	const FWallet& GetWallet() const;
	int32 GetExchange() const;
	/** Skjer ikke noe hvis varen ikke kan kjoepes. */
	void Buy(int32 Index);
	void Exchange();

	TSharedRef<SWidget> BuildTabs();
	TSharedRef<SWidget> BuildSupply(int32 Index);
	TSharedRef<SWidget> BuildSupplies();
	TSharedRef<SWidget> BuildMoonglass();

	TWeakObjectPtr<AMenyActor> Owner;
	FShopFlyt Flow;
};
