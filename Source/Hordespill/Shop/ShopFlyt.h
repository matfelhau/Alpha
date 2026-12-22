#pragma once

#include "CoreMinimal.h"

/** Fanene i shoppen, fra venstre. */
enum class EShopTab : uint8 { Supplies, Weapons, Moonglass };

/** Ren logikk for siden: fane, markering og hvor mye som skal veksles. Uten Slate og verden, saa den kan testes. */
class HORDESPILL_API FShopFlyt
{
public:
	EShopTab GetTab() const { return Tab; }
	/** Gaar rundt i endene. */
	void MoveTab(int32 Step);
	void ShowTab(EShopTab NewTab);

	/** Hvor mange vaapen det er aa velge mellom. */
	void SetNumWeapons(int32 Count) { NumWeapons = Count; }

	/** Varen eller vaapenet som er markert. Moonglass har ingen varer aa markere. */
	int32 GetMarked() const { return Marked; }
	/** Gaar rundt i endene. */
	void Move(int32 Step);
	void Mark(int32 Index);

	/** Hvor langt vaapenet er dreid, i grader. */
	float GetYaw() const { return Yaw; }
	void Turn(float Degrees) { Yaw = FMath::Fmod(Yaw + Degrees, 360.f); }

	/** Moonglass som er valgt til veksling. Aldri mer enn spilleren har. */
	int32 GetExchange(int32 Moonglass) const { return FMath::Clamp(Wanted, 0, Moonglass); }
	void MoveExchange(int32 Step, int32 Moonglass);
	void SetExchangePercent(int32 Percent, int32 Moonglass);
	void ClearExchange() { Wanted = 0; }

private:
	int32 GetCount() const;

	EShopTab Tab = EShopTab::Supplies;
	int32 Marked = 0;
	int32 NumWeapons = 0;
	int32 Wanted = 0;
	float Yaw = 0.f;
};
