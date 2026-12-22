#pragma once

#include "CoreMinimal.h"

/** Id-ene til sidene, til AMenyActor::OpenPage. */
namespace StoryPages
{
	inline const FName Play(TEXT("play-modes"));
	inline const FName Chapter(TEXT("story-chapter"));
	inline const FName Endless(TEXT("story-endless"));
	/** Meldt inn i Meny/TrainingSide.cpp. */
	inline const FName Training(TEXT("training"));
	inline const FName Done(TEXT("story-done"));
}
