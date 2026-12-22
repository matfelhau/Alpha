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
	Status.Value = GetValue(Goal, Facts);
	Status.State = Book.Claimed.Contains(FName(Goal.Id)) ? EGoalState::Claimed : Status.Value >= Goal.Target ? EGoalState::Ready : EGoalState::Open;
	Status.bPinned = Book.Pinned == FName(Goal.Id);
	return Status;
}

TArray<FGoalStatus> GoalRules::GetMilestones(const FGoalFacts& Facts, const FGoalBook& Book)
{
	TArray<FGoalStatus> Series;
	for (const FGoal& Goal : GetGoals())
	{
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

int32 GoalRules::Claim(FName Id, const FGoalFacts& Facts, FGoalBook& Book)
{
	const FGoal* Goal = Find(Id);
	if (!Goal || GetStatus(*Goal, Facts, Book).State != EGoalState::Ready) { return 0; }
	Book.Claimed.Add(Id);
	if (Book.Pinned == Id) { Book.Pinned = FName(); }
	return Goal->Starlight;
}

void FGoalBook::Add(const FGoalRun& Run)
{
	BossKindsInRun = FMath::Max(BossKindsInRun, CountBossKinds(Run));
	Flowers = AddUp(Flowers, Run.Flowers);
}

bool FGoalBook::TogglePin(FName Id)
{
	if (!GoalRules::Find(Id) || Claimed.Contains(Id)) { return false; }
	Pinned = Pinned == Id ? FName() : Id;
	return true;
}

void FGoalBook::Limit()
{
	BossKindsInRun = FMath::Clamp(BossKindsInRun, 0, EnemyKinds::Num);
	Flowers = FMath::Clamp(Flowers, 0, GoalRules::MaxAmount);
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
	const FGoalRun Empty;
	Value = GoalRules::GetValue(*Goal, Facts, &Empty);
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
	Value = GoalRules::GetValue(*Goal, Facts, &Run);
	bDone = Value >= Goal->Target;
	return bDone;
}

float FGoalQuest::GetShown() const
{
	return Goal ? FMath::Clamp((DoneSeconds - DoneTime) / FadeSeconds, 0.f, 1.f) : 0.f;
}
