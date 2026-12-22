#include "HavenLife.h"

namespace
{
	struct FActivity
	{
		const TCHAR* Figure;
		const TCHAR* Doing;
		/** Bare naar stedet er bygget. Count = alltid. */
		EHavenPlace Place = EHavenPlace::Count;
	};

	/** Minst to per figur som alltid gaar, saa det er noe nytt etter hver runde. */
	constexpr FActivity Activities[] =
	{
		{ TEXT("aurora"), TEXT("Watching the sun come up") },
		{ TEXT("aurora"), TEXT("Asking the flowers a question") },
		{ TEXT("aurora"), TEXT("Painting the shelves. All colours."), EHavenPlace::Workshop },
		{ TEXT("lyric"), TEXT("Writing something loud") },
		{ TEXT("lyric"), TEXT("Tuning. Again.") },
		{ TEXT("lyric"), TEXT("Playing for the chairs"), EHavenPlace::Stage },
		{ TEXT("juniper"), TEXT("Watering the lilies") },
		{ TEXT("juniper"), TEXT("Talking to a root") },
		{ TEXT("juniper"), TEXT("Sharpening a garden tool"), EHavenPlace::Workshop },
		{ TEXT("tamsin"), TEXT("Racing her own shadow") },
		{ TEXT("tamsin"), TEXT("Keeping the bonfire going") },
		{ TEXT("tamsin"), TEXT("Dancing in the front row"), EHavenPlace::Stage },
		{ TEXT("isolde"), TEXT("Letting her tea go cold") },
		{ TEXT("isolde"), TEXT("Counting raindrops") },
		{ TEXT("isolde"), TEXT("Writing a very long letter"), EHavenPlace::Library },
		{ TEXT("sable"), TEXT("Late for something") },
		{ TEXT("sable"), TEXT("Playing cards. Winning.") },
		{ TEXT("sable"), TEXT("Reading by one candle"), EHavenPlace::Library },
		{ TEXT("clementine"), TEXT("Baking. Don\u2019t ask.") },
		{ TEXT("clementine"), TEXT("Napping in the sun") },
		{ TEXT("clementine"), TEXT("Handing out cake at the show"), EHavenPlace::Stage },
		{ TEXT("odette"), TEXT("Drawing the cat") },
		{ TEXT("odette"), TEXT("Looking for her red pen") },
		{ TEXT("odette"), TEXT("Fixing the ending of a book"), EHavenPlace::Library },
		{ TEXT("luna"), TEXT("Lying in the grass") },
		{ TEXT("luna"), TEXT("Out looking at the stars") },
		{ TEXT("vesper"), TEXT("Resting under a tree") },
		{ TEXT("vesper"), TEXT("Taking the long way home") },
	};
}

TArray<FHavenVisitor> HavenLife::GetHome(const FHavenFacts& Facts, const FHavenBook& Book)
{
	TArray<FHavenVisitor> Home;
	const int32 Num = Facts.Figures.Num();
	const int32 Runs = FMath::Max(0, Facts.Runs);
	for (int32 Step = 0; Step < FMath::Min(Num, MaxHome); ++Step)
	{
		// To bytter plass med to andre for hver runde, saa alle er innom.
		const int32 Index = (static_cast<int32>(static_cast<int64>(Runs) * 2 % Num) + Step) % Num;
		const FName Figure = Facts.Figures[Index];
		TArray<const FActivity*> Possible;
		for (const FActivity& Each : Activities)
		{
			if (Figure == Each.Figure && (Each.Place == EHavenPlace::Count || HavenRules::IsOpen(Each.Place, Runs, Book))) { Possible.Add(&Each); }
		}
		if (Possible.Num() == 0) { continue; }
		const FActivity& Chosen = *Possible[(Runs + Index) % Possible.Num()];
		Home.Add({ Figure, Chosen.Doing, Chosen.Place });
	}
	return Home;
}
