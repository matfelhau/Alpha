#include "GoalSim.h"

namespace
{
	int32 AddUp(int64 Left, int64 Right) { return static_cast<int32>(FMath::Clamp<int64>(Left + Right, 0, GoalRules::MaxAmount)); }

	int32 CountKills(const int32 (&ByKind)[EnemyKinds::Num], bool bOnlyBosses)
	{
		int32 Sum = 0;
		for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
		{
			if (!bOnlyBosses || EnemyKinds::IsBoss(static_cast<EHordeKind>(Index))) { Sum = AddUp(Sum, ByKind[Index]); }
		}
		return Sum;
	}

	int32 CountBossKinds(const FGoalRun& Run)
	{
		int32 Count = 0;
		for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
		{
			if (Run.KillsByKind[Index] > 0 && EnemyKinds::IsBoss(static_cast<EHordeKind>(Index))) { ++Count; }
		}
		return Count;
	}
}

TConstArrayView<FGoal> GoalRules::GetGoals()
{
	static const FGoal Goals[] =
	{
		{ TEXT("Kills1"), EGoalMeasure::Kills, 1000, 30 },
		{ TEXT("Kills2"), EGoalMeasure::Kills, 10000, 100 },
		{ TEXT("Kills3"), EGoalMeasure::Kills, 50000, 250 },
		{ TEXT("Time1"), EGoalMeasure::LongestRun, 300, 20 },
		{ TEXT("Time2"), EGoalMeasure::LongestRun, 600, 40 },
		{ TEXT("Time3"), EGoalMeasure::LongestRun, 900, 60 },
		{ TEXT("BothBosses"), EGoalMeasure::BossKindsInRun, 2, 80 },
		{ TEXT("Bosses1"), EGoalMeasure::Bosses, 5, 50 },
		{ TEXT("Bosses2"), EGoalMeasure::Bosses, 25, 150 },
		{ TEXT("Flowers1"), EGoalMeasure::Flowers, 500, 20 },
		{ TEXT("Flowers2"), EGoalMeasure::Flowers, 5000, 50 },
		{ TEXT("SkitterHunt"), EGoalMeasure::KindInRun, 40, 30, EHordeKind::Skitter },
		{ TEXT("Thornbacks1"), EGoalMeasure::KindKills, 100, 50, EHordeKind::Thornback },
		{ TEXT("Lampwisps1"), EGoalMeasure::KindKills, 100, 50, EHordeKind::Lampwisp },
		{ TEXT("Runs1"), EGoalMeasure::Runs, 10, 40 },
		{ TEXT("Runs2"), EGoalMeasure::Runs, 50, 120 },
		// Oenskene paa Notice Board i Haven. Teksten staar i Haven/HavenBoard.cpp.
		{ TEXT("WishAurora1"), EGoalMeasure::Bosses, 5, 60, EHordeKind::Count, TEXT("aurora") },
		{ TEXT("WishJuniper1"), EGoalMeasure::Flowers, 500, 40, EHordeKind::Count, TEXT("juniper") },
		{ TEXT("WishLyric1"), EGoalMeasure::Kills, 2000, 40, EHordeKind::Count, TEXT("lyric") },
		{ TEXT("WishTamsin1"), EGoalMeasure::Kills, 1000, 40, EHordeKind::Count, TEXT("tamsin") },
		{ TEXT("WishClementine1"), EGoalMeasure::KindKills, 300, 40, EHordeKind::Skitter, TEXT("clementine") },
		{ TEXT("WishIsolde1"), EGoalMeasure::KindKills, 40, 40, EHordeKind::Thornback, TEXT("isolde") },
		{ TEXT("WishOdette1"), EGoalMeasure::KindKills, 60, 40, EHordeKind::Lampwisp, TEXT("odette") },
		{ TEXT("WishSable1"), EGoalMeasure::Bosses, 3, 60, EHordeKind::Count, TEXT("sable") },
		{ TEXT("WishLuna1"), EGoalMeasure::Flowers, 300, 40, EHordeKind::Count, TEXT("luna") },
		{ TEXT("WishVesper1"), EGoalMeasure::KindKills, 40, 40, EHordeKind::Lancer, TEXT("vesper") },
		{ TEXT("WishAurora2"), EGoalMeasure::Runs, 10, 80, EHordeKind::Count, TEXT("aurora") },
		{ TEXT("WishJuniper2"), EGoalMeasure::Flowers, 2500, 80, EHordeKind::Count, TEXT("juniper") },
		{ TEXT("WishLyric2"), EGoalMeasure::Kills, 10000, 80, EHordeKind::Count, TEXT("lyric") },
		{ TEXT("WishTamsin2"), EGoalMeasure::KindKills, 1500, 80, EHordeKind::Skitter, TEXT("tamsin") },
		{ TEXT("WishClementine2"), EGoalMeasure::Runs, 8, 80, EHordeKind::Count, TEXT("clementine") },
		{ TEXT("WishIsolde2"), EGoalMeasure::KindKills, 150, 80, EHordeKind::Lampwisp, TEXT("isolde") },
		{ TEXT("WishOdette2"), EGoalMeasure::KindKills, 150, 80, EHordeKind::Lancer, TEXT("odette") },
		{ TEXT("WishSable2"), EGoalMeasure::Bosses, 10, 100, EHordeKind::Count, TEXT("sable") },
		{ TEXT("WishLuna2"), EGoalMeasure::Runs, 12, 80, EHordeKind::Count, TEXT("luna") },
		{ TEXT("WishVesper2"), EGoalMeasure::KindKills, 150, 80, EHordeKind::Thornback, TEXT("vesper") },
	};
	return Goals;
}

const FGoal* GoalRules::Find(FName Id)
{
	for (const FGoal& Goal : GetGoals()) { if (Id == FName(Goal.Id)) { return &Goal; } }
	return nullptr;
}

int32 GoalRules::GetValue(const FGoal& Goal, const FGoalFacts& Facts, const FGoalRun* Run)
{
	const int32 Kind = static_cast<int32>(Goal.Kind);
	const bool bKnownKind = Kind < EnemyKinds::Num;
	switch (Goal.Measure)
	{
	case EGoalMeasure::Kills: return AddUp(CountKills(Facts.KillsByKind, false), Run ? CountKills(Run->KillsByKind, false) : 0);
	case EGoalMeasure::LongestRun: return FMath::FloorToInt32(FMath::Clamp(Run ? Run->Seconds : Facts.LongestRun, 0.f, 86400.f));
	// Runden teller foerst naar den er over.
	case EGoalMeasure::Runs: return Facts.Runs;
	case EGoalMeasure::Bosses: return AddUp(CountKills(Facts.KillsByKind, true), Run ? CountKills(Run->KillsByKind, true) : 0);
	case EGoalMeasure::BossKindsInRun: return Run ? CountBossKinds(*Run) : Facts.BossKindsInRun;
	case EGoalMeasure::KindKills: return bKnownKind ? AddUp(Facts.KillsByKind[Kind], Run ? Run->KillsByKind[Kind] : 0) : 0;
	case EGoalMeasure::KindInRun: return bKnownKind ? (Run ? Run->KillsByKind[Kind] : Facts.MostInRun[Kind]) : 0;
	case EGoalMeasure::Flowers: return AddUp(Facts.Flowers, Run ? Run->Flowers : 0);
	}
	return 0;
}

FGoalStatus GoalRules::GetStatus(const FGoal& Goal, const FGoalFacts& Facts, const FGoalBook& Book)
{
	FGoalStatus Status;
	Status.Goal = &Goal;
	const int32* Before = Book.Before.Find(FName(Goal.Id));
	// Et oenske som ikke er tatt imot, har ikke begynt.
	if (!Goal.IsWish()) { Status.Value = GetValue(Goal, Facts); }
	else if (Before) { Status.Value = FMath::Max(0, GetValue(Goal, Facts) - *Before); }
	Status.State = Book.Claimed.Contains(FName(Goal.Id)) ? EGoalState::Claimed : Status.Value >= Goal.Target ? EGoalState::Ready : EGoalState::Open;
	Status.bPinned = Book.Pinned == FName(Goal.Id);
	return Status;
}

TArray<FGoalStatus> GoalRules::GetMilestones(const FGoalFacts& Facts, const FGoalBook& Book)
{
	TArray<FGoalStatus> Series;
	for (const FGoal& Goal : GetGoals())
	{
		if (Goal.IsWish()) { continue; }
		const FGoalStatus Status = GetStatus(Goal, Facts, Book);
		if (Series.Num() == 0 || !Series.Last().Goal->IsSameSeries(Goal)) { Series.Add(Status); }
		else if (Series.Last().State == EGoalState::Claimed) { Series.Last() = Status; }
	}
	TArray<FGoalStatus> Sorted;
	for (const EGoalState State : { EGoalState::Ready, EGoalState::Open, EGoalState::Claimed })
	{
		for (const FGoalStatus& Status : Series) { if (Status.State == State) { Sorted.Add(Status); } }
	}
	return Sorted;
}

bool GoalRules::Accept(const FGoal& Goal, const FGoalFacts& Facts, FGoalBook& Book)
{
	const FName Id(Goal.Id);
	if (!Goal.IsWish() || Goal.IsPerRun() || Book.Before.Contains(Id) || Book.Claimed.Contains(Id)) { return false; }
	Book.Before.Add(Id, GetValue(Goal, Facts));
	return true;
}

int32 GoalRules::Claim(FName Id, const FGoalFacts& Facts, FGoalBook& Book)
{
	const FGoal* Goal = Find(Id);
	if (!Goal || GetStatus(*Goal, Facts, Book).State != EGoalState::Ready) { return 0; }
	Book.Claimed.Add(Id);
	Book.Before.Remove(Id);
	if (Book.Pinned == Id) { Book.Pinned = FName(); }
	return Goal->Starlight;
}

bool GoalRules::Settle(TConstArrayView<FName> Paid, FGoalBook& Book)
{
	const int32 Before = Book.Claimed.Num();
	for (const FName Id : Paid) { Book.Claimed.AddUnique(Id); }
	Book.Limit();
	return Book.Claimed.Num() != Before;
}

bool FGoalBook::TogglePin(FName Id)
{
	if (!GoalRules::Find(Id) || Claimed.Contains(Id)) { return false; }
	Pinned = Pinned == Id ? FName() : Id;
	return true;
}

void FGoalBook::Limit()
{
	if (!GoalRules::Find(Pinned) || Claimed.Contains(Pinned)) { Pinned = FName(); }
}

void FGoalQuest::Start(const FGoalFacts& InFacts, const FGoalBook& Book)
{
	Facts = InFacts;
	bDone = false;
	DoneTime = 0.f;
	Value = 0;
	Goal = GoalRules::Find(Book.Pinned);
	if (!Goal) { return; }
	if (GoalRules::GetStatus(*Goal, Facts, Book).State != EGoalState::Open) { Goal = nullptr; return; }
	const int32* Started = Book.Before.Find(Book.Pinned);
	Before = Started ? *Started : 0;
	const FGoalRun Empty;
	Value = FMath::Max(0, GoalRules::GetValue(*Goal, Facts, &Empty) - Before);
}

bool FGoalQuest::Update(float DeltaSeconds, const FGoalRun& Run)
{
	if (!Goal) { return false; }
	if (bDone)
	{
		DoneTime += DeltaSeconds;
		if (DoneTime >= DoneSeconds) { Goal = nullptr; }
		return false;
	}
	Value = FMath::Max(0, GoalRules::GetValue(*Goal, Facts, &Run) - Before);
	bDone = Value >= Goal->Target;
	return bDone;
}

float FGoalQuest::GetShown() const
{
	return Goal ? FMath::Clamp((DoneSeconds - DoneTime) / FadeSeconds, 0.f, 1.f) : 0.f;
}
