#include "RunQuest.h"

#include "../Fiender/PatternSim.h"

void FRunQuestWatch::Update(float Seconds, const FVector2f& Place, float Health, bool bRing)
{
	Now = Seconds;
	if (Health < LastHealth) { HurtAt = Now; }
	LastHealth = Health;

	if (bRing && !bWasRing)
	{
		Middle = Place;
		RingAt = Now;
		bInside = true;
	}
	bWasRing = bRing;
	if (!bInside) { return; }
	if (Now - RingAt > RingSeconds) { bInside = false; }
	else if ((Place - Middle).Size() > PatternTuning::Distance)
	{
		bInside = false;
		++Rings;
	}
}

TConstArrayView<FRunQuest> FRunQuests::GetGroup(int32 Group)
{
	static const FRunQuest Hunts[] =
	{
		{ ERunQuest::Kills, 20, 5, EHordeKind::Skitter },
		{ ERunQuest::Kills, 3, 8, EHordeKind::Thornback },
		{ ERunQuest::Kills, 5, 8, EHordeKind::Lancer },
		{ ERunQuest::Kills, 5, 8, EHordeKind::Lampwisp },
	};
	static const FRunQuest Growth[] =
	{
		{ ERunQuest::Level, 8, 5 },
		{ ERunQuest::Level, 12, 8 },
		{ ERunQuest::Survive, 300, 8 },
		{ ERunQuest::Kills, 500, 8 },
	};
	static const FRunQuest Feats[] =
	{
		{ ERunQuest::Rings, 1, 8 },
		{ ERunQuest::Unhurt, 60, 5 },
		{ ERunQuest::Bosses, 1, 10 },
	};
	switch (Group)
	{
	case 0: return Hunts;
	case 1: return Growth;
	default: return Feats;
	}
}

void FRunQuests::Start(int32 Seed)
{
	FRandomStream Random(Seed);
	for (int32 Index = 0; Index < Num; ++Index)
	{
		const TConstArrayView<FRunQuest> Group = GetGroup(Index);
		// Hopper over den fra forrige runde.
		const int32 Before = Picked[Index];
		int32 Next = Random.RandRange(0, Group.Num() - (Before == INDEX_NONE ? 1 : 2));
		if (Before != INDEX_NONE && Next >= Before) { ++Next; }
		Picked[Index] = Next;
		Rows[Index] = FRow();
		Rows[Index].Quest = &Group[Next];
	}
}

void FRunQuests::Stop()
{
	for (FRow& Row : Rows) { Row = FRow(); }
}

int32 FRunQuests::GetValue(const FRunQuest& Quest, const FRunQuestFacts& Facts)
{
	switch (Quest.Measure)
	{
	case ERunQuest::Level: return Facts.Level;
	case ERunQuest::Survive: return FMath::FloorToInt32(Facts.Seconds);
	case ERunQuest::Unhurt: return FMath::FloorToInt32(Facts.Unhurt);
	case ERunQuest::Rings: return Facts.Rings;
	default: break;
	}
	int32 Sum = 0;
	for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
	{
		const EHordeKind Kind = static_cast<EHordeKind>(Index);
		const bool bCounts = Quest.Measure == ERunQuest::Bosses ? EnemyKinds::IsBoss(Kind) : Quest.Kind == EHordeKind::Count || Quest.Kind == Kind;
		if (bCounts) { Sum += Facts.KillsByKind[Index]; }
	}
	return Sum;
}

int32 FRunQuests::Update(float DeltaSeconds, const FRunQuestFacts& Facts)
{
	int32 Starlight = 0;
	for (FRow& Row : Rows)
	{
		if (!Row.Quest) { continue; }
		if (Row.bDone)
		{
			Row.DoneTime += DeltaSeconds;
			continue;
		}
		Row.Value = GetValue(*Row.Quest, Facts);
		if (Row.Value < Row.Quest->Target) { continue; }
		Row.bDone = true;
		Starlight += Row.Quest->Starlight;
	}
	return Starlight;
}
