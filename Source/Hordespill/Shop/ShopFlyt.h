#pragma once

#include "CoreMinimal.h"

/** Fanene i shoppen, fra venstre. */
enum class EShopTab : uint8 { Supplies, Moonglass };

/** Ren logikk for siden: fane, markering og hvor mye som skal veksles. Uten Slate og verden, saa den kan testes. */
class HORDESPILL_API FShopFlyt
{
public:
	EShopTab GetTab() const { return Tab; }
	void MoveTab(int32 Step);
	void ShowTab(EShopTab NewTab);

	/** Varen som er markert. Moonglass har ingen varer aa markere. */
	int32 GetMarked() const { return Marked; }
	/** Gaar rundt i endene. */
	void Move(int32 Step);
	void Mark(int32 Index);

	/** Moonglass som er valgt til veksling. Aldri mer enn spilleren har. */
	int32 GetExchange(int32 Moonglass) const { return FMath::Clamp(Wanted, 0, Moonglass); }
	void MoveExchange(int32 Step, int32 Moonglass);
	void SetExchangePercent(int32 Percent, int32 Moonglass);
	void ClearExchange() { Wanted = 0; }

private:
	EShopTab Tab = EShopTab::Supplies;
	int32 Marked = 0;
	int32 Wanted = 0;
};
