#include "TeamShare.h"

#include "RecordBook.h"

void TeamShare::GiveFlowers(TArray<FRunMate>& Team, int32 Flowers, bool bSecond)
{
	const FName Bloom = RecordRules::GetKey(EHordeElement::Bloom);
	int32 Owner = INDEX_NONE;
	for (int32 Index = 0; Index < Team.Num(); ++Index)
	{
		if (Team[Index].Element != Bloom && !(bSecond && Index == 0)) { continue; }
		if (Owner != INDEX_NONE) { return; }
		Owner = Index;
	}
	if (Owner != INDEX_NONE) { Team[Owner].Flowers = FMath::Max(0, Flowers); }
}

int32 TeamShare::GetCrown(const TArray<FRunMate>& Team)
{
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < Team.Num(); ++Index)
	{
		if (Team[Index].Damage > 0.0 && (Best == INDEX_NONE || Team[Index].Damage > Team[Best].Damage)) { Best = Index; }
	}
	return Best;
}

TArray<int32> TeamShare::GetPercents(const TArray<FRunMate>& Team)
{
	TArray<int32> Percents;
	Percents.Init(0, Team.Num());
	const int32 Crown = GetCrown(Team);
	if (Crown == INDEX_NONE) { return Percents; }
	double Sum = 0.0;
	for (const FRunMate& Mate : Team) { Sum += FMath::Max(0.0, Mate.Damage); }
	int32 Left = 100;
	for (int32 Index = 0; Index < Team.Num(); ++Index)
	{
		Percents[Index] = FMath::RoundToInt32(100.0 * FMath::Max(0.0, Team[Index].Damage) / Sum);
		Left -= Percents[Index];
	}
	// Avrundingen merkes minst hos den som gjorde mest.
	Percents[Crown] += Left;
	return Percents;
}
