#pragma once

#include "CoreMinimal.h"

/** En evne slik Characters-siden viser den. */
struct FMenyEvne
{
	FString Name;
	FString Text;
	/** false = ikke i spillet ennaa. */
	bool bReady = false;
};

struct FMenyFigur
{
	FName Id;
	FString Name;
	FString Element;
	/** Tom naar vaapenet ikke er bestemt. Da skjules linjen. */
	FString Weapon;
	FString Tagline;
	FLinearColor Tint = FLinearColor::White;
	TArray<FMenyEvne> Abilities;
	/** Vises paa podiet naar figuren ikke er spillbar. Ligger utenfor git og kan mangle. */
	FString WeaponMesh;
	bool bPlayable = false;
};

/**
 * Det menyene vet om figurene. Midlertidig: byttes ut med den felles figurlisten naar den er klar.
 * Bare dette laget skal endres da, for menyene leser ikke figurer noe annet sted.
 */
namespace MenyFigurer
{
	HORDESPILL_API const TArray<FMenyFigur>& All();
	HORDESPILL_API int32 GetSelected();
	/** false hvis figuren ikke finnes eller ikke er spillbar. Valget beholdes da. */
	HORDESPILL_API bool Select(int32 Index);
}
