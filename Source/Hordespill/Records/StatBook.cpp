#include "StatBook.h"

#include "RecordBook.h"

namespace
{
	constexpr double MaxSum = 1.0e15;
	const TCHAR* const UnknownKey = TEXT("Unknown");

	void Plus(int32& Now, int32 More) { Now = static_cast<int32>(FMath::Clamp<int64>(static_cast<int64>(Now) + FMath::Max(0, More), 0, RecordRules::MaxAmount)); }
	void Plus(double& Now, double More) { Now = FMath::Min(Now + (FMath::IsFinite(More) ? FMath::Max(0.0, More) : 0.0), MaxSum); }

	void Hold(int32& Number) { Number = FMath::Clamp(Number, 0, RecordRules::MaxAmount); }
	void Hold(float& Number) { Number = FMath::IsFinite(Number) ? FMath::Clamp(Number, 0.f, static_cast<float>(RecordRules::MaxAmount)) : 0.f; }
	void Hold(double& Number) { Number = FMath::IsFinite(Number) ? FMath::Clamp(Number, 0.0, MaxSum) : 0.0; }
	void Hold(FDateTime& When)
	{
		if (When.GetTicks() < 0 || When.GetTicks() > FDateTime::MaxValue().GetTicks()) { When = FDateTime(0); }
	}

	FName GetEnemyKey(EHordeKind Kind)
	{
		const FName Key = RecordRules::GetKey(Kind);
		return Key.IsNone() ? FName(UnknownKey) : Key;
	}
}

int32 FPastRun::GetLevel(FName Card) const
{
	const FPastCard* Found = Cards.FindByPredicate([Card](const FPastCard& Entry) { return Entry.Key == Card; });
	return Found ? Found->Level : 0;
}

FVector2f FPastRun::GetPlace(float Time) const
{
	const float At = FMath::Clamp(Time / PathStep, 0.f, Path.Num() - 1.f);
	const int32 From = FMath::Min(FMath::FloorToInt32(At), Path.Num() - 2);
	return FMath::Lerp(Path[From], Path[From + 1], At - From);
}

bool FStatBook::Add(const FRunRecord& Run, const FDateTime& Now)
{
	if (!RecordRules::Counts(Run)) { return false; }
	const FRunTally& Tally = Run.Tally;
	Plus(Runs, 1);
	Plus(Kills, Run.Kills);
	Plus(Seconds, Run.Seconds);
	for (int32 Index = 0; Index < RunStats::NumSums; ++Index)
	{
		if (Tally.Sums[Index] > 0.0) { Plus(Sums.FindOrAdd(RunStats::GetKey(static_cast<ERunSum>(Index))), Tally.Sums[Index]); }
	}
	for (int32 Index = 0; Index < RunStats::NumPeaks; ++Index)
	{
		const double Value = Tally.Peaks[Index];
		if (Value <= 0.0) { continue; }
		const ERunPeak Peak = static_cast<ERunPeak>(Index);
		FPeakRecord& Best = Peaks.FindOrAdd(RunStats::GetKey(Peak));
		if (Best.Value <= 0.0 || (RunStats::IsLowestBest(Peak) ? Value < Best.Value : Value > Best.Value)) { Best = FPeakRecord{ Value, Run.Character, Now }; }
	}
	for (const TPair<FName, double>& Entry : Tally.Damage)
	{
		if (Entry.Value > 0.0) { Plus(Damage.FindOrAdd(Entry.Key), Entry.Value); }
	}
	for (int32 Index = 0; Index <= EnemyKinds::Num; ++Index)
	{
		if (Tally.HitsByKind[Index] > 0) { Plus(HitsBy.FindOrAdd(GetEnemyKey(static_cast<EHordeKind>(Index))), Tally.HitsByKind[Index]); }
	}
	if (Run.bDied) { Plus(EndedBy.FindOrAdd(GetEnemyKey(Tally.LastHit)), 1); }
	else { Plus(Abandoned, 1); }

	const int32 Hits = FMath::RoundToInt32(Tally.Get(ERunSum::Hits));
	FCharacterStat& Character = Characters.FindOrAdd(Run.Character);
	Plus(Character.Runs, 1);
	Plus(Character.Kills, Run.Kills);
	Plus(Character.Seconds, Run.Seconds);
	Plus(Character.Damage, Tally.Get(ERunSum::Damage));
	Plus(Character.Distance, Tally.Get(ERunSum::Distance));
	Plus(Character.Hits, Hits);

	FPastRun& Entry = Past.AddDefaulted_GetRef();
	Entry.When = Now;
	Entry.Character = Run.Character;
	Entry.Element = RecordRules::GetKey(Run.Element);
	Entry.Seconds = Run.Seconds;
	Entry.Level = Run.Level;
	Entry.Kills = Run.Kills;
	Entry.BestMinute = FMath::RoundToInt32(Tally.Get(ERunPeak::MinuteKills));
	Entry.Damage = Tally.Get(ERunSum::Damage);
	Entry.Distance = Tally.Get(ERunSum::Distance);
	Entry.Hits = Hits;
	Entry.bDied = Run.bDied;
	if (Run.bDied) { Entry.EndedBy = RecordRules::GetKey(Tally.LastHit); }
	for (const FBossFight& Fight : Run.Fights)
	{
		if (!Fight.bDefeated || RecordRules::GetKey(Fight.Kind).IsNone()) { continue; }
		Entry.Bosses.Add(RecordRules::GetKey(Fight.Kind));
		Entry.BossTimes.Add(Fight.At);
	}

	Entry.BiggestHit = { Tally.BiggestHit.Value, Tally.BiggestHit.Time };
	Entry.Streak = { Tally.Streak.Value, Tally.Streak.Time };
	Entry.Closest = { Tally.Closest.Value, Tally.Closest.Time };
	Entry.PathStep = Tally.Path.Step;
	Entry.Path = Tally.Path.Points;
	Entry.PathKills = Tally.Path.Kills;
	Entry.ChestTimes = Tally.Chests;

	for (const TPair<FName, FRunCard>& Seen : Tally.Cards)
	{
		if (Seen.Key.IsNone()) { continue; }
		FCardRecord& Card = Cards.FindOrAdd(Seen.Key);
		Plus(Card.Offered, Seen.Value.Offered);
		Plus(Card.Picked, Seen.Value.Picked);
		Plus(Card.Granted, Seen.Value.Granted);
		Card.BestStars = FMath::Max(Card.BestStars, Seen.Value.BestStars);
		// Et kort som bare ble vist, er ikke funnet.
		if (Seen.Value.Level <= 0 && Seen.Value.Picked <= 0 && Seen.Value.Granted <= 0) { continue; }
		if (!Card.IsFound()) { Card.Found = Now; }
		Plus(Card.Runs, 1);
		Card.BestLevel = FMath::Max(Card.BestLevel, Seen.Value.Level);
		Card.LongestRun = FMath::Max(Card.LongestRun, Run.Seconds);
		Plus(Card.With.FindOrAdd(Run.Character), 1);
		FPastCard& Kept = Entry.Cards.AddDefaulted_GetRef();
		Kept.Key = Seen.Key;
		Kept.Level = Seen.Value.Level;
	}
	Entry.Team = Tally.Team;
	double Most = 0.0;
	for (const TPair<FName, double>& Seen : Tally.CardDamage)
	{
		if (Seen.Key.IsNone() || Seen.Value <= Most) { continue; }
		Most = Seen.Value;
		Entry.BestCard.Key = Seen.Key;
	}
	Entry.BestCard.Percent = Entry.Damage > 0.0 ? FMath::Clamp(FMath::RoundToInt32(100.0 * Most / Entry.Damage), 0, 100) : 0;
	if (Entry.BestCard.Percent > 0)
	{
		FCardRecord& Card = Cards.FindOrAdd(Entry.BestCard.Key);
		const FRunCard* Seen = Tally.Cards.Find(Entry.BestCard.Key);
		Entry.BestCard.Stars = Seen ? Seen->BestStars : 0;
		Entry.BestCard.Before = Card.Best;
		Plus(Card.Best, 1);
	}
	else { Entry.BestCard = FPastBest(); }
	if (Past.Num() > StatRules::MaxRuns) { Past.RemoveAt(0, Past.Num() - StatRules::MaxRuns); }

	if (First.GetTicks() == 0) { First = Now; }
	const FDateTime Today = Now.GetDate();
	if (Today != LastDay)
	{
		const bool bNextDay = LastDay.GetTicks() > 0 && Today - LastDay == FTimespan::FromDays(1.0);
		Streak = bNextDay ? Streak + 1 : 1;
		BestStreak = FMath::Max(BestStreak, Streak);
		Plus(Days, 1);
		LastDay = Today;
	}
	if (Hours.Num() != StatRules::NumHours) { Hours.Init(0.f, StatRules::NumHours); }
	const FDateTime Began = Now - FTimespan::FromSeconds(Run.Seconds);
	Hours[static_cast<int32>(Began.GetDayOfWeek()) * 24 + Began.GetHour()] += Run.Seconds;
	return true;
}

double FStatBook::Get(ERunSum Sum) const
{
	const double* Found = Sums.Find(RunStats::GetKey(Sum));
	return Found ? *Found : 0.0;
}

const FPeakRecord& FStatBook::GetPeak(ERunPeak Peak) const
{
	static const FPeakRecord None;
	const FPeakRecord* Found = Peaks.Find(RunStats::GetKey(Peak));
	return Found ? *Found : None;
}

const FCardRecord& FStatBook::GetCard(FName Key) const
{
	static const FCardRecord None;
	const FCardRecord* Found = Cards.Find(Key);
	return Found ? *Found : None;
}

void FStatBook::Limit()
{
	Hold(Runs);
	Hold(Kills);
	Hold(Seconds);
	Hold(Abandoned);
	Hold(Days);
	Hold(Streak);
	Hold(BestStreak);
	Hold(First);
	Hold(LastDay);
	for (TPair<FName, double>& Entry : Sums) { Hold(Entry.Value); }
	for (TPair<FName, double>& Entry : Damage) { Hold(Entry.Value); }
	for (TPair<FName, int32>& Entry : HitsBy) { Hold(Entry.Value); }
	for (TPair<FName, int32>& Entry : EndedBy) { Hold(Entry.Value); }
	for (TPair<FName, FPeakRecord>& Entry : Peaks)
	{
		Hold(Entry.Value.Value);
		Hold(Entry.Value.When);
	}
	for (TPair<FName, FCardRecord>& Entry : Cards)
	{
		FCardRecord& Card = Entry.Value;
		for (int32* Number : { &Card.Offered, &Card.Picked, &Card.Granted, &Card.BestStars, &Card.BestLevel, &Card.Runs, &Card.Best }) { Hold(*Number); }
		Card.BestStars = FMath::Min(Card.BestStars, 5);
		Hold(Card.LongestRun);
		Hold(Card.Found);
		for (TPair<FName, int32>& Used : Card.With) { Hold(Used.Value); }
	}
	for (TPair<FName, FCharacterStat>& Entry : Characters)
	{
		Hold(Entry.Value.Runs);
		Hold(Entry.Value.Kills);
		Hold(Entry.Value.Seconds);
		Hold(Entry.Value.Damage);
		Hold(Entry.Value.Distance);
		Hold(Entry.Value.Hits);
	}
	if (Hours.Num() != StatRules::NumHours) { Hours.Reset(); }
	for (float& Hour : Hours) { Hold(Hour); }
	if (Past.Num() > StatRules::MaxRuns) { Past.RemoveAt(0, Past.Num() - StatRules::MaxRuns); }
	for (FPastRun& Run : Past)
	{
		Hold(Run.When);
		Hold(Run.Seconds);
		Hold(Run.Level);
		Hold(Run.Kills);
		Hold(Run.BestMinute);
		Hold(Run.Damage);
		Hold(Run.Distance);
		Hold(Run.Hits);
		for (FPastCard& Card : Run.Cards) { Hold(Card.Level); }
		for (FPastMark* Mark : { &Run.BiggestHit, &Run.Streak, &Run.Closest })
		{
			Hold(Mark->Value);
			Hold(Mark->Time);
		}
		Hold(Run.PathStep);
		Hold(Run.BestCard.Percent);
		Run.BestCard.Percent = FMath::Min(Run.BestCard.Percent, 100);
		Hold(Run.BestCard.Stars);
		Run.BestCard.Stars = FMath::Min(Run.BestCard.Stars, 5);
		Hold(Run.BestCard.Before);
		if (Run.Team.Num() > 3) { Run.Team.SetNum(3); }
		for (FRunMate& Mate : Run.Team)
		{
			Hold(Mate.Damage);
			Hold(Mate.Healed);
			Hold(Mate.Flowers);
		}
		for (int32& Count : Run.PathKills) { Hold(Count); }
		for (float& Time : Run.BossTimes) { Hold(Time); }
		for (float& Time : Run.ChestTimes) { Hold(Time); }
		bool bWhole = Run.PathKills.Num() == Run.Path.Num() && Run.Path.Num() <= FRunPath::MaxPoints;
		for (const FVector2f& Place : Run.Path) { bWhole &= !Place.ContainsNaN(); }
		if (!bWhole)
		{
			Run.Path.Reset();
			Run.PathKills.Reset();
		}
	}
}
