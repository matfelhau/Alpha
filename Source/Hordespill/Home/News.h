#pragma once

#include "CoreMinimal.h"
#include "HomeBook.h"

/** Noe som kan faa en prikk i menyen. */
struct FNewsItem
{
	/** Siden prikken staar paa, f.eks. milestones eller characters. */
	FName Place;
	/** Navnet paa selve nyheten, f.eks. goal.Kills1. Skal vaere nytt naar noe nytt skjer. */
	FName Id;
};

/** Prikkene i menyen, og kortet med det nye i versjonen. */
namespace News
{
	/** Sidene med egne nyheter. Navnene er Id til siden i menyen. */
	inline const FName Characters(TEXT("characters"));
	inline const FName Milestones(TEXT("milestones"));
	/** Siden aapnes fra Milestones, saa prikken staar der. */
	inline const FName Secrets(TEXT("secrets"));

	inline constexpr int32 MaxSeen = 400;
	inline constexpr int32 NumPoints = 3;

	/** Foerste gang spillet aapnes er alt nytt, saa da skal ingenting ha prikk. true naar noe ble endret. */
	HORDESPILL_API bool Start(FHomeBook& Book, TConstArrayView<FNewsItem> Items);
	/** Antallet paa siden som ikke er sett. */
	HORDESPILL_API int32 Count(const FHomeBook& Book, TConstArrayView<FNewsItem> Items, FName Place);
	/** Siden er aapnet. true naar noe ble endret. */
	HORDESPILL_API bool MarkSeen(FHomeBook& Book, TConstArrayView<FNewsItem> Items, FName Place);
	/** De eldste glemmes naar det blir for mange. */
	HORDESPILL_API void Trim(FHomeBook& Book);

	/** v7.1 er nyere enn v7. Alt er nyere enn en tom versjon, og ingenting er nyere enn det samme. */
	HORDESPILL_API bool IsNewer(const FString& Version, const FString& Than);
	/** Kortet vises en gang etter en oppdatering. Ikke for en ny spiller, og ikke naar man gaar tilbake til en eldre versjon. */
	HORDESPILL_API bool ShouldShowVersion(const FHomeBook& Book, const FString& Current, bool bHasPlayed);
}
