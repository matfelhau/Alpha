#pragma once

#include "CoreMinimal.h"
#include "../HordeRoster.h"

/** En evne slik Characters-siden viser den. */
struct FMenyEvne
{
	FString Name;
	FString Text;
	/** false = ikke i spillet ennaa. */
	bool bReady = false;
};

/** Et vaapen figuren kan bruke. */
struct FMenyVaapen
{
	FName Id;
	FString Name;
	/** Hva slags vaapen det er, f.eks. guitar axe. */
	FString Kind;
	bool bEquipped = false;
};

/** En figur slik menyene viser den: figurlisten (HordeRoster.h) med tekst og farge. */
struct FMenyFigur
{
	FName Id;
	FString Name;
	/** Static Mesh, tom naar modellen mangler. */
	FString WeaponMesh;
	FString Tagline;
	TArray<FMenyEvne> Abilities;
	bool bPlayable = false;
};

namespace MenyFigurer
{
	/** Aldri tom. Bygges av figurlisten foerste gang. */
	HORDESPILL_API const TArray<FMenyFigur>& All();
	HORDESPILL_API int32 GetSelected(const UObject* WorldContext);

	HORDESPILL_API FString GetElementName(EHordeElement Element);
	HORDESPILL_API FLinearColor GetTint(EHordeElement Element);

	// Elementet og vaapenet til hver figur. Siden viser et valg naar det er mer enn ett aa velge i.
	HORDESPILL_API EHordeElement GetElement(const UObject* WorldContext, int32 Figure);
	HORDESPILL_API TArray<EHordeElement> GetElements(const UObject* WorldContext, int32 Figure);
	HORDESPILL_API bool SetElement(const UObject* WorldContext, int32 Figure, EHordeElement Element);
	/** Tom naar figuren ikke har noe vaapen aa bruke. */
	HORDESPILL_API TArray<FMenyVaapen> GetWeapons(const UObject* WorldContext, int32 Figure);
	HORDESPILL_API bool EquipWeapon(const UObject* WorldContext, int32 Figure, FName Weapon);
}
