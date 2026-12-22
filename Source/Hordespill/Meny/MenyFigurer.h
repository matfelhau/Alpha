#pragma once

#include "CoreMinimal.h"
#include "../HordeRoster.h"

/** En evne slik Characters-siden viser den. {Element} i navnet byttes med det valgte elementet. */
struct FMenyEvne
{
	FString Name;
	FString Text;
	/** false = ikke i spillet ennaa. */
	bool bReady = false;
	/** Navnet i figurlisten. */
	FName Id;
};

/** Et vaapen figuren kan bruke. */
struct FMenyVaapen
{
	FName Id;
	FString Name;
	/** Hva slags vaapen det er, f.eks. guitar axe. */
	FString Kind;
	bool bEquipped = false;
	/** Stjerner, 3 til 5. */
	int32 Rarity = 3;
	/** Det vaapenet gjoer, som tekst. Tom til effekten virker i spillet. */
	FString Passive;
	/** Laget for denne figuren. */
	bool bSignature = false;
	/** Slik det virker for denne figuren. 1 = uendret. */
	FHordeWeaponStats Stats;
	/** Static Mesh, tom naar modellen mangler. */
	FString Model;
};

/** En figur slik menyene viser den: figurlisten (HordeRoster.h) med tekst og farge. */
struct FMenyFigur
{
	FName Id;
	FString Name;
	FString Tagline;
	TArray<FMenyEvne> Abilities;
	bool bPlayable = false;
	/** Bare navn, tekst og modell er klare. Siden viser verken element, vaapen eller evner. */
	bool bUndecided = false;
};

namespace MenyFigurer
{
	/** Aldri tom. Bygges av figurlisten foerste gang. */
	HORDESPILL_API const TArray<FMenyFigur>& All();
	HORDESPILL_API int32 GetSelected(const UObject* WorldContext);
	/** Figuren paa forsiden. INDEX_NONE naar ingen er satt, eller modellen mangler. */
	HORDESPILL_API int32 GetCover();

	/** Navnet paa en evne uten elementet, f.eks. Trail. Tomt naar den ikke finnes. */
	HORDESPILL_API FString GetAbilityName(FName Id);
	HORDESPILL_API FString GetElementName(EHordeElement Element);
	/** Vaapentypen slik den heter i menyene. */
	HORDESPILL_API FString GetWeaponKind(EHordeHold Hold);
	/** Navnet paa effekten elementet legger paa fienden. */
	HORDESPILL_API const TCHAR* GetEffectName(EHordeElement Element);
	HORDESPILL_API FLinearColor GetTint(EHordeElement Element);

	// Elementet og vaapenet til hver figur. Uten Selection vises det figurlisten sier, og ingenting kan byttes. Siden viser et valg naar det er mer enn ett aa velge i.
	HORDESPILL_API EHordeElement GetElement(UHordeSelection* Selection, int32 Figure);
	HORDESPILL_API TArray<EHordeElement> GetElements(UHordeSelection* Selection, int32 Figure);
	HORDESPILL_API bool SetElement(UHordeSelection* Selection, int32 Figure, EHordeElement Element);
	/** Med navn etter det valgte elementet. */
	HORDESPILL_API TArray<FMenyEvne> GetAbilities(UHordeSelection* Selection, int32 Figure);
	/** Navnet slik det vises paa figuren som er valgt. Tomt naar hun ikke har evnen. */
	HORDESPILL_API FString GetAbilityName(UHordeSelection* Selection, FName Ability);
	/** Tom naar figuren ikke har noe vaapen aa bruke. */
	HORDESPILL_API TArray<FMenyVaapen> GetWeapons(UHordeSelection* Selection, int32 Figure);
	/** Det som er tatt i bruk. Uten navn naar figuren ikke har noe. */
	HORDESPILL_API FMenyVaapen GetEquipped(UHordeSelection* Selection, int32 Figure);
	HORDESPILL_API bool EquipWeapon(UHordeSelection* Selection, int32 Figure, FName Weapon);
}
