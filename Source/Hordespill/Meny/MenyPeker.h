#pragma once

#include "CoreMinimal.h"

class UGameViewportClient;

/** Musepekeren i spillets egen stil. Tegnes av Windows, saa den foelger haanden ogsaa naar bildefrekvensen faller. */
namespace MenyPeker
{
	/** Der klikket treffer, som andel av bildet. Maa stemme med spissen i Verktoy/lag_musepeker.py. */
	inline const FVector2D HotSpot(4.0 / 48.0, 4.0 / 48.0);

	/** Bildene under Content, uten endelse. Unreal tar med alle filer som begynner likt, saa det ene navnet kan ikke vaere starten paa det andre. Den lyse vises over det som kan klikkes, og i runden. */
	inline const TCHAR* const Dark = TEXT("Meny/Peker/peker_vanlig");
	inline const TCHAR* const Bright = TEXT("Meny/Peker/peker_valg");

	/** Laster bildene. false naar et mangler, og da staar Windows-pekeren der. */
	HORDESPILL_API bool Load(UGameViewportClient& Viewport);
	/** Uten dette kommer pekeren foerst naar musa har vaert ute av vinduet. */
	HORDESPILL_API void Refresh(UGameViewportClient& Viewport);
}
