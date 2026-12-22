#pragma once

#include "CoreMinimal.h"
#include "../Shop/ShopFlyt.h"
#include "../Summon/SummonSim.h"
#include "Widgets/SCompoundWidget.h"

class AMenyActor;
struct FHordeWeapon;
struct FMenyUtsnitt;

/** Shoppen: varene for Starlight, vaapnene for Shards, og vekslingen fra Moonglass. Starter alltid paa Supplies. */
class SShopSide : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SShopSide) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& Args, AMenyActor* InOwner);
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	/** Dreier vaapenet mens musa dras. */
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;

	FShopFlyt& GetFlow() { return Flow; }
	/** Vaapenet som er markert, eller tomt. */
	FMenyUtsnitt GetView() const;
	/** Kjoeper det som er markert, gir vaapenet et steg med Temper, eller veksler det som er valgt. */
	void Confirm();
	void SetExchangePercent(int32 Percent);

private:
	const FWallet& GetWallet() const;
	int32 GetExchange() const;
	/** Skjer ikke noe hvis varen ikke kan kjoepes. */
	void Buy(int32 Index);
	void Exchange();
	const FSummonBook& GetBook() const;
	/** null naar ingen vaapen er oppe. */
	const FHordeWeapon* GetWeapon() const;
	bool CanTrade() const;
	/** Kjoeper vaapenet, eller gir det et steg med Temper hvis spilleren har det. */
	void Trade();
	/** Bare naar noe faktisk ble kjoept eller byttet. */
	void PlayEffect(bool bWentThrough) const;

	TSharedRef<SWidget> BuildTabs();
	TSharedRef<SWidget> BuildSupply(int32 Index);
	TSharedRef<SWidget> BuildSupplies();
	TSharedRef<SWidget> BuildWeapons();
	TSharedRef<SWidget> BuildWeaponDetails();
	TSharedRef<SWidget> BuildMoonglass();

	TWeakObjectPtr<AMenyActor> Owner;
	FShopFlyt Flow;
	FSummonPool Pool;
	/** Alle med 4 stjerner, og de med 5 som spilleren har. */
	TArray<FName> Weapons;
};
