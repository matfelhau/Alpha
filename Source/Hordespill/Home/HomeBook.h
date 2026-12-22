#pragma once

#include "CoreMinimal.h"
#include "HomeBook.generated.h"

/** Det hovedmenyen husker mellom gangene. Navnene paa feltene er lagret paa disk, saa de kan ikke byttes. */
USTRUCT()
struct HORDESPILL_API FHomeBook
{
	GENERATED_BODY()

	/** Nyhetene spilleren har sett, eldste foerst. */
	UPROPERTY() TArray<FName> Seen;
	/** Det som fantes foerste gang, er merket som sett. */
	UPROPERTY() bool bStarted = false;
	/** Versjonen What's New sist ble vist for. */
	UPROPERTY() FString Version;
	/** En bit for hvert av hintene i EFirstStep som er gjort. */
	UPROPERTY() int32 Steps = 0;
	/** Tom = ikke valgt. */
	UPROPERTY() FString Name;
	/** Maalet som ga tittelen. None = den alle har. */
	UPROPERTY() FName Title;
	/** Se MenuScene::GetKey. None = dag. */
	UPROPERTY() FName Scene;

	/** Oedelagte verdier fra disk skal ikke stoppe spillet. */
	void Limit();
};
