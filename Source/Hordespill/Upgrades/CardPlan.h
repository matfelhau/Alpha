#pragma once

#include "CoreMinimal.h"
#include "UpgradeSim.h"

/** Kortene i den rekkefoelgen spilleren vil ha dem, og favorittene. Ren C++, saa den kan testes alene. */
class HORDESPILL_API FCardPlan
{
public:
	/** Alle kortene med nivaaer. Mend staar ikke i listen. */
	static constexpr int32 Num = static_cast<int32>(EHordeUpgrade::Mend);
	static constexpr int32 MaxFavourites = 3;

	/** Navnet paa kortet i lagringen. Bare kort med nivaaer. */
	static const TCHAR* GetKey(EHordeUpgrade Card);

	FCardPlan();

	const TArray<EHordeUpgrade>& GetOrder() const { return Order; }
	/** Flytter kortet til en annen plass. De mellom rykker en plass. */
	void Move(int32 From, int32 To);
	bool IsFavourite(EHordeUpgrade Card) const { return Favourites.Contains(Card); }
	int32 GetNumFavourites() const { return Favourites.Num(); }
	/** false naar listen er full. */
	bool ToggleFavourite(EHordeUpgrade Card);
	/** Plassen til kortet Auto Pick tar: Fusion foerst, saa et nytt element eller spesialkort, og saa det som staar hoeyest i listen. */
	int32 Pick(const TArray<FUpgradeOffer>& Offer) const;

	// Navn med komma mellom. Ukjente navn hoppes over, og kort som mangler, kommer sist. Da taaler filen bytte av versjon begge veier.
	FString WriteOrder() const { return Write(Order); }
	FString WriteFavourites() const { return Write(Favourites); }
	void Read(const FString& InOrder, const FString& InFavourites);

private:
	static FString Write(const TArray<EHordeUpgrade>& Cards);
	static TArray<EHordeUpgrade> Parse(const FString& Names);

	TArray<EHordeUpgrade> Order;
	TArray<EHordeUpgrade> Favourites;
};
