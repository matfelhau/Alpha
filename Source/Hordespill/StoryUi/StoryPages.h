#pragma once

#include "CoreMinimal.h"

/** Id-ene til sidene, til AMenyActor::OpenPage. */
namespace StoryPages
{
	inline const FName Play(TEXT("play-modes"));
	/** Kartet over kapitlene. Meldt inn i StoryMapPage.cpp. */
	inline const FName Map(TEXT("story-map"));
	inline const FName Chapter(TEXT("story-chapter"));
	inline const FName Endless(TEXT("story-endless"));
	/** Meldt inn i Meny/TrainingSide.cpp. */
	inline const FName Training(TEXT("training"));
	inline const FName Done(TEXT("story-done"));
	/** Begge meldt inn i RushPages.cpp. */
	inline const FName Rush(TEXT("boss-rush"));
	inline const FName RushDone(TEXT("boss-rush-done"));
}
