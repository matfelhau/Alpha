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

/** En figur slik menyene viser den: figurlisten (HordeRoster.h) med tekst og farge. */
struct FMenyFigur
{
	FName Id;
	FString Name;
	FString Element;
	/** Tom naar vaapenet ikke er bestemt. Da skjules plassen. */
	FString Weapon;
	/** Hva slags vaapen det er, f.eks. guitar axe. */
	FString WeaponKind;
	/** Static Mesh, tom naar modellen mangler. */
	FString WeaponMesh;
	FString Tagline;
	FLinearColor Tint = FLinearColor::White;
	TArray<FMenyEvne> Abilities;
	bool bPlayable = false;
};

namespace MenyFigurer
{
	/** Aldri tom. Bygges av figurlisten foerste gang. */
	HORDESPILL_API const TArray<FMenyFigur>& All();
	HORDESPILL_API int32 GetSelected(const UObject* WorldContext);
}
