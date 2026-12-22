#include "TalentVisning.h"

#include "MenyFigurer.h"

namespace
{
	struct FTalentText
	{
		const TCHAR* Figure;
		int32 Talent;
		const TCHAR* Icon;
		const TCHAR* LevelThree;
		const TCHAR* LevelFive;
	};

	/** Hva nivaa 3 og 5 gjoer. Rekkefoelgen er grunnangrepet, Q og E. */
	const FTalentText Texts[] = {
		{ TEXT("aurora"), 0, TEXT(""), TEXT("The sweep reaches farther."), TEXT("Every third sweep is a full circle.") },
		{ TEXT("aurora"), 1, TEXT("Trail"), TEXT("The trail lasts twice as long."), TEXT("The trail follows enemies.") },
		{ TEXT("aurora"), 2, TEXT("Burst"), TEXT("Pushes enemies farther away."), TEXT("Bursts again after one second.") },
		{ TEXT("lyric"), 0, TEXT(""), TEXT("The ring reaches farther."), TEXT("Every fourth beat sends a double ring.") },
		{ TEXT("lyric"), 1, TEXT(""), TEXT("One miss doesn't break the chain."), TEXT("A full chain stops enemies.") },
		{ TEXT("lyric"), 2, TEXT(""), TEXT("Repeats two more rings."), TEXT("Can be used twice in a row.") },
		{ TEXT("juniper"), 0, TEXT(""), TEXT("The sweep is wider."), TEXT("Every fifth sweep is a full circle.") },
		{ TEXT("juniper"), 1, TEXT(""), TEXT("Plants five more flowers."), TEXT("Rooted enemies take more damage.") },
		{ TEXT("juniper"), 2, TEXT(""), TEXT("The explosions reach farther."), TEXT("Some flowers grow back.") },
	};
}

FTalentVisning FTalentVisning::Read(FName Figure, const TArray<FMenyEvne>& Abilities, const FTalentBook& Book, int32 InEmbers, int32 InMarked, bool bAllReady)
{
	FTalentVisning View;
	View.Embers = InEmbers;
	for (int32 Index = 0; Index < FMath::Min(Abilities.Num(), TalentRules::NumTalents); ++Index)
	{
		const FTalentText* Words = nullptr;
		for (const FTalentText& Entry : Texts)
		{
			if (Figure == Entry.Figure && Index == Entry.Talent) { Words = &Entry; }
		}
		FTalentRad& Row = View.Rows.AddDefaulted_GetRef();
		Row.Name = Abilities[Index].Name;
		Row.Text = Abilities[Index].Text;
		Row.Level = Book.GetLevel(Figure, Index);
		Row.bAbility = Abilities[Index].bReady || bAllReady;
		// Uten tekst vet ikke spilleren hva nivaaene gir, og da selges de ikke.
		Row.bReady = Words && (bAllReady || (Abilities[Index].bReady && TalentRules::IsReady(Figure, Index)));
		if (!Words) { continue; }
		Row.Icon = FName(Words->Icon);
		if (!Row.bReady) { continue; }
		Row.LevelThree = Words->LevelThree;
		Row.LevelFive = Words->LevelFive;
	}
	if (View.Rows.Num() == 0) { return View; }
	View.Marked = FMath::Clamp(InMarked, 0, View.Rows.Num() - 1);
	const FTalentRad& Row = View.Rows[View.Marked];
	View.Answer = Book.Check(Figure, View.Marked, InEmbers, Row.bReady);
	View.Price = Row.bReady ? TalentRules::GetPrice(Row.Level) : 0;
	return View;
}
