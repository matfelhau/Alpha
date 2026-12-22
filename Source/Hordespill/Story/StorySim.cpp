#include "StorySim.h"

void FStorySim::Start(int32 InChapter, int32 InRun, const FStoryRun& InData)
{
	*this = FStorySim();
	Data = &InData;
	Chapter = InChapter;
	Run = InRun;
	State = EStoryState::Running;
	Wait = InData.Pause;
	for (const FVector2f& Position : InData.Places)
	{
		FStoryPlace& Place = Places.AddDefaulted_GetRef();
		Place.Position = Position;
		Place.bShown = InData.Kind == EStoryGoal::Cut;
	}
}

bool FStorySim::Step(float DeltaSeconds, const FStoryMoment& Moment)
{
	if (State == EStoryState::Cleared && !bEnded)
	{
		Since += DeltaSeconds;
		bEnded = Since >= StoryRules::ClearedSeconds;
		return bEnded;
	}
	if (State != EStoryState::Running) { return false; }

	Time = Moment.RunTime;
	Kills = Moment.Kills;
	bBossDown = Moment.bBossDown;
	StepPlaces(DeltaSeconds, Moment);
	if (IsGoalMet(Moment))
	{
		State = EStoryState::Cleared;
		Next = INDEX_NONE;
		bInRing = false;
		return false;
	}
	if (Data->Kind != EStoryGoal::Survive && Data->Seconds > 0.f && Time >= Data->Seconds)
	{
		State = EStoryState::Failed;
		bEnded = true;
		return true;
	}
	return false;
}

void FStorySim::StepPlaces(float DeltaSeconds, const FStoryMoment& Moment)
{
	if (Places.Num() == 0) { return; }
	if (Data->Kind == EStoryGoal::Reach)
	{
		const bool bOpen = Places.ContainsByPredicate([](const FStoryPlace& Place) { return Place.bShown && !Place.bDone; });
		if (!bOpen)
		{
			Wait -= DeltaSeconds;
			const int32 Hidden = Places.IndexOfByPredicate([](const FStoryPlace& Place) { return !Place.bShown; });
			if (Wait <= 0.f && Hidden != INDEX_NONE)
			{
				Places[Hidden].bShown = true;
				Wait = Data->Pause;
			}
		}
	}

	Next = INDEX_NONE;
	bInRing = false;
	float Nearest = 0.f;
	for (int32 Index = 0; Index < Places.Num(); ++Index)
	{
		const FStoryPlace& Place = Places[Index];
		if (!Place.bShown || Place.bDone) { continue; }
		const float Distance = (Place.Position - Moment.Player).Size();
		if (Next != INDEX_NONE && Distance >= Nearest) { continue; }
		Next = Index;
		Nearest = Distance;
	}
	bInRing = Next != INDEX_NONE && Nearest <= Data->Radius;
	if (bInRing) { Extra += (Data->Rush - 1.f) * DeltaSeconds; }

	const float Part = DeltaSeconds / FMath::Max(Data->HoldTime, 0.01f);
	for (int32 Index = 0; Index < Places.Num(); ++Index)
	{
		FStoryPlace& Place = Places[Index];
		if (Place.bDone) { continue; }
		Place.Held = FMath::Clamp(Place.Held + (bInRing && Index == Next ? Part : -Part * StoryRules::Slip), 0.f, 1.f);
		Place.bDone = Place.Held >= 1.f;
	}
}

bool FStorySim::IsGoalMet(const FStoryMoment& Moment) const
{
	switch (Data->Kind)
	{
	case EStoryGoal::Survive: return Moment.RunTime >= Data->Seconds;
	case EStoryGoal::Reach:
	case EStoryGoal::Cut: return GetDone() == Places.Num();
	case EStoryGoal::Boss: return Moment.bBossDown;
	}
	return false;
}

bool FStorySim::GetUp()
{
	if (State != EStoryState::Running || bFallen) { return false; }
	bFallen = true;
	return true;
}

void FStorySim::Fail()
{
	if (State == EStoryState::Running) { State = EStoryState::Failed; }
	bEnded = true;
}

int32 FStorySim::GetDone() const
{
	if (!Data) { return 0; }
	if (Data->Kind == EStoryGoal::Survive) { return FMath::Min(FMath::FloorToInt(Time / 60.f), GetNeeded()); }
	if (Data->Kind == EStoryGoal::Boss) { return bBossDown ? 1 : 0; }
	int32 Done = 0;
	for (const FStoryPlace& Place : Places) { Done += Place.bDone ? 1 : 0; }
	return Done;
}

int32 FStorySim::GetNeeded() const
{
	if (!Data) { return 0; }
	if (Data->Kind == EStoryGoal::Survive) { return FMath::CeilToInt(Data->Seconds / 60.f); }
	return Data->Kind == EStoryGoal::Boss ? 1 : Places.Num();
}

bool FStorySim::GetTimeLeft(float& OutSeconds) const
{
	if (!Data || Data->Seconds <= 0.f) { return false; }
	OutSeconds = FMath::Max(0.f, Data->Seconds - Time);
	return true;
}

int32 FStorySim::GetStars() const
{
	if (State != EStoryState::Cleared) { return 0; }
	const bool bThird = Data->Star == EStoryStar::Time ? Time <= Data->StarSeconds : Kills >= Data->StarKills;
	return StoryStars::Cleared | (bFallen ? 0 : StoryStars::NoFall) | (bThird ? StoryStars::Third : 0);
}
