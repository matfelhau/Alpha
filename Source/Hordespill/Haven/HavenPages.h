#pragma once

#include "CoreMinimal.h"

/** Id til sidene i Haven. Meldes inn i HavenPages.cpp. */
namespace HavenPages
{
	inline const FName Hub(TEXT("haven"));
	inline const FName Build(TEXT("haven-build"));
	inline const FName Talk(TEXT("haven-talk"));
	inline const FName Trophies(TEXT("haven-trophies"));
	inline const FName Board(TEXT("haven-board"));
	inline const FName Library(TEXT("haven-library"));
	inline const FName Stage(TEXT("haven-stage"));

	bool IsHaven(FName Page);
	/** Figuren spilleren gikk bort til sist. */
	FName GetSubject();
}
