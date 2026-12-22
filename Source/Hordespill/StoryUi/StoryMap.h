#pragma once

#include "CoreMinimal.h"
#include "../Meny/RundeTegning.h"

struct FSlateBrush;
struct FStoryBook;

/** Kartet over historien. Stedene kommer fra StoryData, saa et nytt kapittel faar plass av seg selv. */

struct FMapPlaceView
{
	/** Kapittel 1 har nummer 1. */
	int32 Number = 1;
	/** Tom naar kapitlet ikke finnes ennaa. */
	FString Title;
	int32 Stars = 0;
	int32 MostStars = 0;
	/** Neste runde i kapitlet. Tom naar det er ferdig eller laast. */
	FString Next;
	bool bOpen = false;
	bool bDone = false;

	bool IsMade() const { return !Title.IsEmpty(); }
};

struct FStoryMapView
{
	/** Saa mange steder vises alltid. De uten kapittel er skygger. */
	static constexpr int32 LeastPlaces = 5;

	TArray<FMapPlaceView> Places;
	/** Kapitlet spilleren er kommet til. */
	int32 Current = 0;

	static FStoryMapView Make(const FStoryBook& Book);
	bool IsOpen(int32 Place) const { return Places.IsValidIndex(Place) && Places[Place].bOpen; }
	/** Linjen under stedet som er markert. */
	FString GetLine(int32 Place) const;
};

namespace StoryMap
{
	struct FSpot
	{
		FVector2f Center;
		/** Halve bredden paa ruteren. */
		float Reach;
	};
	/** Stedet midt paa en skjerm som er Width bred. Det markerte er stoerre. */
	FSpot GetSpot(int32 Place, int32 Count, bool bMarked, float Width);
	/** Stedet under musa, eller INDEX_NONE. */
	int32 Find(const FVector2f& Point, int32 Count, int32 Marked, float Width);
	/** Hoeyre og venstre foelger stien. Opp og ned gaar til naboen som ligger den veien. */
	int32 Move(int32 From, int32 Across, int32 Down, int32 Count);

	/** Backdrop dekker skjermen. FindPicture gir bildet til et kapittel, og kan gi null. Glow er 0..1 og puster rolig. */
	void Draw(const RundeTegning::FPen& Pen, const FStoryMapView& View, int32 Marked, const FSlateBrush* Backdrop, TFunctionRef<const FSlateBrush*(int32 Number)> FindPicture, float Glow);
}
