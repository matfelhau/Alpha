#pragma once

#include "CoreMinimal.h"

/** Id til sidene i Haven. Meldes inn i HavenPages.cpp. */
namespace HavenPages
{
	inline const FName Hub(TEXT("haven"));
	inline const FName Build(TEXT("haven-build"));
	inline const FName Trophies(TEXT("haven-trophies"));
	inline const FName Board(TEXT("haven-board"));
	inline const FName Library(TEXT("haven-library"));
	inline const FName Stage(TEXT("haven-stage"));

	/** Det tegnede huset staar bare bak forsiden. De andre sidene har hagen, der de som er hjemme staar selv, og hovedmenyen har sitt eget. */
	inline FName GetBackdrop(FName Page) { return Page == Hub ? FName(TEXT("haven")) : FName(); }

	/** Ogsaa samtalene som foeres her, se Samtale::FAnswers. */
	bool IsHaven(FName Page);
}
