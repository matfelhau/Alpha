#pragma once

#include "CoreMinimal.h"
#include "FirstSteps.h"
#include "MenuScene.h"
#include "News.h"

/** Teksten til Home, paa engelsk. Egen fil ved siden av GameText.h, saa den kan endres uten aa roere de andre skjermene. */
namespace HomeText
{
	inline const TCHAR* const Profile = TEXT("Profile");
	inline const TCHAR* const DefaultName = TEXT("Player One");
	inline const TCHAR* const BestTime = TEXT("Best time");
	inline const TCHAR* const Runs = TEXT("Runs");
	inline const TCHAR* const Bosses = TEXT("Bosses");
	inline const TCHAR* const Favorite = TEXT("Favorite");
	inline const TCHAR* const NoFavorite = TEXT("Play a run to find your favorite");
	inline const TCHAR* const Scene = TEXT("Menu scene");
	inline const TCHAR* const Entering = TEXT("Entering the meadow");
	inline const TCHAR* const YouAttack = TEXT("You attack on your own");
	inline const TCHAR* const Continue = TEXT("Continue");

	inline const TCHAR* const KeyName = TEXT("N");
	inline const TCHAR* const HintName = TEXT("Change name");
	inline const TCHAR* const HintSave = TEXT("Save");
	inline const TCHAR* const HintCancel = TEXT("Cancel");
	inline const TCHAR* const HintTitle = TEXT("Change title");
	inline const TCHAR* const KeyScene = TEXT("M");

	/** 2 new characters. Tom naar Count er 0. */
	HORDESPILL_API FString GetNews(FName Place, int32 Count);
	/** Version 7 */
	HORDESPILL_API FString GetVersion(const FString& Version);
	HORDESPILL_API const TCHAR* GetName(EMenuScene Scene);
	HORDESPILL_API FString GetStepNumber(int32 Number, int32 Total);
	HORDESPILL_API const TCHAR* GetTitle(EFirstStep Step);
	HORDESPILL_API const TCHAR* GetDetail(EFirstStep Step);

	/** Ett tips om figuren. Number velger hvilket, og gaar rundt. Ukjente figurer faar et tips om spillet. To linjer, delt med linjeskift. */
	HORDESPILL_API const TCHAR* GetTip(FName Character, int32 Number);
	HORDESPILL_API int32 CountTips(FName Character);
}
