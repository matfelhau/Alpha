#pragma once

#include "CoreMinimal.h"

/**
 * All tekst spilleren kan se, paa engelsk. Nye tekster legges her, ikke i koden som tegner dem.
 * Navn paa figurer og vaapen staar i Config/DefaultGame.ini.
 */
namespace GameText
{
	inline const TCHAR* const WindowTitle = TEXT("Horde");

	// Maalerne under spillet
	inline const TCHAR* const Kills = TEXT("Kills");
	inline const TCHAR* const Enemies = TEXT("Enemies");
	inline const TCHAR* const Level = TEXT("Level");
	inline const TCHAR* const Time = TEXT("Time");
	inline FString LevelNumber(int32 Number) { return FString::Printf(TEXT("Level %d"), Number); }
	inline FString LevelUp(int32 Number) { return FString::Printf(TEXT("Level %d!"), Number); }
	inline FString Fps(int32 Number) { return FString::Printf(TEXT("%d FPS"), Number); }

	// Hint i starten
	inline const TCHAR* const MoveHint = TEXT("WASD or arrow keys to move   \u2022   Attacks fire on their own");
	inline const TCHAR* const KeyHint = TEXT("R: new run   \u2022   Esc: pause");

	// Pause
	inline const TCHAR* const Paused = TEXT("Paused");
	inline const TCHAR* const ClickToPlay = TEXT("Click the window to play");

	// Doed
	inline const TCHAR* const Defeat = TEXT("Burned Out");
	inline const TCHAR* const PressRestart = TEXT("Press R for a new run");
}
