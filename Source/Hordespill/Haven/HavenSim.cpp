#include "HavenSim.h"

void FHavenBook::Limit()
{
	TArray<FName> Kept;
	for (const FName& Place : Built) { if (!Place.IsNone()) { Kept.AddUnique(Place); } }
	Built = MoveTemp(Kept);
	Talks.Remove(FName());
}

int32 FHavenFacts::GetWins() const
{
	int32 Sum = 0;
	for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
	{
		if (EnemyKinds::IsBoss(static_cast<EHordeKind>(Index))) { Sum = FMath::Min(Sum + FMath::Clamp(WinsByKind[Index], 0, 1000000), 1000000); }
	}
	return Sum;
}

FName HavenRules::GetKey(EHavenPlace Place)
{
	switch (Place)
	{
	case EHavenPlace::Board: return TEXT("board");
	case EHavenPlace::Trophies: return TEXT("trophies");
	case EHavenPlace::Workshop: return TEXT("workshop");
	case EHavenPlace::Library: return TEXT("library");
	case EHavenPlace::Stage: return TEXT("stage");
	default: return FName();
	}
}

TConstArrayView<EHavenPlace> HavenRules::GetChoices()
{
	static const EHavenPlace Choices[] = { EHavenPlace::Workshop, EHavenPlace::Library, EHavenPlace::Stage };
	return Choices;
}

int32 HavenRules::GetLevel(int32 RunsPlayed)
{
	int32 Level = 1;
	while (Level < MaxLevel && RunsPlayed >= Runs[Level]) { ++Level; }
	return Level;
}

float HavenRules::GetProgress(int32 RunsPlayed)
{
	const int32 Level = GetLevel(RunsPlayed);
	if (Level >= MaxLevel) { return 1.f; }
	const int32 From = Runs[Level - 1];
	return FMath::Clamp(static_cast<float>(RunsPlayed - From) / (Runs[Level] - From), 0.f, 1.f);
}

int32 HavenRules::GetRunsLeft(int32 RunsPlayed)
{
	const int32 Level = GetLevel(RunsPlayed);
	return Level >= MaxLevel ? 0 : Runs[Level] - FMath::Max(0, RunsPlayed);
}

EHavenPlace HavenRules::GetNext(int32 RunsPlayed)
{
	return GetLevel(RunsPlayed) == 1 ? EHavenPlace::Trophies : EHavenPlace::Count;
}

bool HavenRules::IsOpen(EHavenPlace Place, int32 RunsPlayed, const FHavenBook& Book)
{
	if (Place == EHavenPlace::Board) { return true; }
	if (Place == EHavenPlace::Trophies) { return GetLevel(RunsPlayed) >= 2; }
	return Place < EHavenPlace::Count && Book.Built.Contains(GetKey(Place));
}

int32 HavenRules::CountPending(int32 RunsPlayed, const FHavenBook& Book)
{
	int32 Known = 0;
	for (const EHavenPlace Place : GetChoices()) { if (Book.Built.Contains(GetKey(Place))) { ++Known; } }
	const int32 Slots = FMath::Clamp(GetLevel(RunsPlayed) - FirstChoice + 1, 0, GetChoices().Num());
	return FMath::Max(0, Slots - Known);
}

bool HavenRules::Build(EHavenPlace Place, int32 RunsPlayed, FHavenBook& Book)
{
	if (!GetChoices().Contains(Place) || IsOpen(Place, RunsPlayed, Book) || CountPending(RunsPlayed, Book) == 0) { return false; }
	Book.Built.Add(GetKey(Place));
	return true;
}
