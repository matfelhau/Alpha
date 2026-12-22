#include "RunCounter.h"

FName RunStats::GetKey(ERunSum Sum)
{
	switch (Sum)
	{
	case ERunSum::Damage: return TEXT("Damage");
	case ERunSum::Distance: return TEXT("Distance");
	case ERunSum::StillSeconds: return TEXT("StillSeconds");
	case ERunSum::KillsStanding: return TEXT("KillsStanding");
	case ERunSum::LowSeconds: return TEXT("LowSeconds");
	case ERunSum::KillsLow: return TEXT("KillsLow");
	case ERunSum::CloseCalls: return TEXT("CloseCalls");
	case ERunSum::Hits: return TEXT("Hits");
	case ERunSum::Shots: return TEXT("Shots");
	case ERunSum::DamageTaken: return TEXT("DamageTaken");
	case ERunSum::BossSeconds: return TEXT("BossSeconds");
	case ERunSum::KillsWithBoss: return TEXT("KillsWithBoss");
	case ERunSum::KillsFirstMinute: return TEXT("KillsFirstMinute");
	case ERunSum::Choices: return TEXT("Choices");
	case ERunSum::ChoiceSeconds: return TEXT("ChoiceSeconds");
	case ERunSum::PickedLeft: return TEXT("PickedLeft");
	case ERunSum::PickedMiddle: return TEXT("PickedMiddle");
	case ERunSum::PickedRight: return TEXT("PickedRight");
	case ERunSum::Stars: return TEXT("Stars");
	case ERunSum::FiveStars: return TEXT("FiveStars");
	case ERunSum::Granted: return TEXT("Granted");
	case ERunSum::Up: return TEXT("Up");
	case ERunSum::Right: return TEXT("Right");
	case ERunSum::Down: return TEXT("Down");
	case ERunSum::Left: return TEXT("Left");
	case ERunSum::Flowers: return TEXT("Flowers");
	default: return NAME_None;
	}
}

FName RunStats::GetKey(ERunPeak Peak)
{
	switch (Peak)
	{
	case ERunPeak::Damage: return TEXT("Damage");
	case ERunPeak::Distance: return TEXT("Distance");
	case ERunPeak::MinuteKills: return TEXT("MinuteKills");
	case ERunPeak::SecondDamage: return TEXT("SecondDamage");
	case ERunPeak::MostAlive: return TEXT("MostAlive");
	case ERunPeak::UnhurtSeconds: return TEXT("UnhurtSeconds");
	case ERunPeak::StillSeconds: return TEXT("StillSeconds");
	case ERunPeak::Farthest: return TEXT("Farthest");
	case ERunPeak::Hits: return TEXT("Hits");
	case ERunPeak::Stars: return TEXT("Stars");
	case ERunPeak::Cards: return TEXT("Cards");
	case ERunPeak::LowestHealth: return TEXT("LowestHealth");
	case ERunPeak::ShortestRun: return TEXT("ShortestRun");
	case ERunPeak::Bosses: return TEXT("Bosses");
	default: return NAME_None;
	}
}

void FRunTally::Reach(ERunPeak Peak, double Value)
{
	double& Best = Peaks[static_cast<int32>(Peak)];
	if (Value > 0.0 && (Best <= 0.0 || (RunStats::IsLowestBest(Peak) ? Value < Best : Value > Best))) { Best = Value; }
}

void FRunPath::Update(float Time, const FVector2f& Place, int32 TotalKills)
{
	if (Time < Step * Points.Num()) { return; }
	if (Points.Num() >= MaxPoints)
	{
		// Annethvert punkt blir igjen, og drapene foelger med til det neste.
		const int32 Half = MaxPoints / 2;
		for (int32 Index = 0; Index < Half; ++Index)
		{
			Points[Index] = Points[2 * Index];
			Kills[Index] = Kills[2 * Index] + (Index > 0 ? Kills[2 * Index - 1] : 0);
		}
		Counted -= Kills.Last();
		Points.SetNum(Half);
		Kills.SetNum(Half);
		Step *= 2.f;
		if (Time < Step * Points.Num()) { return; }
	}
	const int32 New = FMath::Max(0, TotalKills - Counted);
	Counted += New;
	// Hopper bildet over flere punkter, stod spilleren stille imens.
	while (Points.Num() < MaxPoints && Step * Points.Num() <= Time)
	{
		Points.Add(Place);
		Kills.Add(0);
	}
	Kills.Last() = New;
}

void FRunCounter::Update(const FRunMoment& Now)
{
	Tally.Path.Update(Now.Time, Now.Place, Now.Kills);
	if (Now.BiggestHit > Tally.BiggestHit.Value) { Tally.BiggestHit = { Now.BiggestHit, Now.Time }; }
	if (Now.BestStreak > Tally.Streak.Value) { Tally.Streak = { static_cast<double>(Now.BestStreak), Now.Time }; }
	if (!bStarted)
	{
		bStarted = true;
		Last = Now;
		Start = Now.Place;
		StillSince = UnhurtSince = Now.Time;
		KillsAt.Add(Now.Kills);
		DamageAt = Now.Damage;
		return;
	}
	const float Seconds = Now.Time - Last.Time;
	if (Seconds <= 0.f) { return; }

	const FVector2f Moved = (Now.Place - Last.Place) / 100.f;
	const float Length = Moved.Size();
	const int32 NewKills = FMath::Max(0, Now.Kills - Last.Kills);
	Tally.Add(ERunSum::Distance, Length);
	Tally.Add(Moved.X > 0.f ? ERunSum::Up : ERunSum::Down, FMath::Abs(Moved.X));
	Tally.Add(Moved.Y > 0.f ? ERunSum::Right : ERunSum::Left, FMath::Abs(Moved.Y));
	Tally.Reach(ERunPeak::Farthest, (Now.Place - Start).Size() / 100.f);
	if (Length < RunStats::StillSpeed * Seconds)
	{
		Tally.Add(ERunSum::StillSeconds, Seconds);
		Tally.Add(ERunSum::KillsStanding, NewKills);
		Tally.Reach(ERunPeak::StillSeconds, Now.Time - StillSince);
	}
	else { StillSince = Now.Time; }

	const float Share = Now.Health / FMath::Max(1.f, Now.MaxHealth);
	if (Now.Health > 0.f && Share < RunStats::LowHealth)
	{
		Tally.Add(ERunSum::LowSeconds, Seconds);
		Tally.Add(ERunSum::KillsLow, NewKills);
		if (Lowest <= 0.f || Share < Lowest)
		{
			Lowest = Share;
			Low = { Now.Health, Now.Time };
		}
	}
	else if (Lowest > 0.f && Share >= RunStats::SafeHealth)
	{
		Tally.Add(ERunSum::CloseCalls, 1.0);
		Tally.Reach(ERunPeak::LowestHealth, 100.0 * Lowest);
		Lowest = 0.f;
		if (Tally.Closest.Value <= 0.0 || Low.Value < Tally.Closest.Value) { Tally.Closest = Low; }
	}
	Tally.Reach(ERunPeak::UnhurtSeconds, Now.Time - UnhurtSince);
	Tally.Reach(ERunPeak::MostAlive, Now.Alive);
	if (Now.bBoss)
	{
		Tally.Add(ERunSum::BossSeconds, Seconds);
		Tally.Add(ERunSum::KillsWithBoss, NewKills);
	}
	if (Now.Time <= 60.f) { Tally.Add(ERunSum::KillsFirstMinute, NewKills); }

	// Hopper bildet over flere sekunder, fordeles skaden paa dem.
	const int32 Whole = FMath::FloorToInt32(Now.Time);
	const int32 Passed = Whole - (KillsAt.Num() - 1);
	if (Passed > 0)
	{
		while (KillsAt.Num() <= Whole) { KillsAt.Add(Now.Kills); }
		Tally.Reach(ERunPeak::MinuteKills, Now.Kills - KillsAt[FMath::Max(0, Whole - 60)]);
		Tally.Reach(ERunPeak::SecondDamage, (Now.Damage - DamageAt) / Passed);
		DamageAt = Now.Damage;
	}
	Last = Now;
}

void FRunCounter::AddHit(EHordeKind Kind, float Damage, bool bShot)
{
	const int32 Index = FMath::Clamp(static_cast<int32>(Kind), 0, EnemyKinds::Num);
	++Tally.HitsByKind[Index];
	Tally.LastHit = Kind;
	Tally.Add(ERunSum::Hits, 1.0);
	Tally.Add(ERunSum::Shots, bShot ? 1.0 : 0.0);
	Tally.Add(ERunSum::DamageTaken, FMath::Max(0.f, Damage));
	UnhurtSince = Last.Time;
}

void FRunCounter::AddOffer(TConstArrayView<FName> Keys)
{
	for (const FName Key : Keys)
	{
		if (Open.Contains(Key)) { continue; }
		Open.Add(Key);
		++Tally.Cards.FindOrAdd(Key).Offered;
	}
}

void FRunCounter::AddPick(FName Key, int32 Slot, int32 Stars, double Seconds)
{
	Open.Reset();
	FRunCard& Card = Tally.Cards.FindOrAdd(Key);
	++Card.Picked;
	Card.BestStars = FMath::Max(Card.BestStars, Stars);
	Tally.Add(ERunSum::Choices, 1.0);
	Tally.Add(ERunSum::Stars, Stars);
	Tally.Add(ERunSum::FiveStars, Stars >= 5 ? 1.0 : 0.0);
	if (Slot < 0 || Slot >= 3) { return; }
	Tally.Add(ERunSum::ChoiceSeconds, FMath::Clamp(Seconds, 0.0, RunStats::MaxChoice));
	Tally.Add(static_cast<ERunSum>(static_cast<int32>(ERunSum::PickedLeft) + Slot), 1.0);
}

void FRunCounter::AddGranted(FName Key, int32 Stars)
{
	FRunCard& Card = Tally.Cards.FindOrAdd(Key);
	++Card.Granted;
	Card.BestStars = FMath::Max(Card.BestStars, Stars);
	Tally.Add(ERunSum::Granted, 1.0);
}

FRunTally FRunCounter::Finish(const TMap<FName, int32>& Levels, bool bDied) const
{
	FRunTally Result = Tally;
	for (const TPair<FName, int32>& Entry : Levels)
	{
		if (Entry.Value > 0) { Result.Cards.FindOrAdd(Entry.Key).Level = Entry.Value; }
	}
	Result.Sums[static_cast<int32>(ERunSum::Damage)] = Last.Damage;
	Result.Reach(ERunPeak::Damage, Last.Damage);
	Result.Reach(ERunPeak::Distance, Result.Get(ERunSum::Distance));
	Result.Reach(ERunPeak::Hits, Result.Get(ERunSum::Hits));
	Result.Reach(ERunPeak::Stars, Result.Get(ERunSum::Stars));
	Result.Reach(ERunPeak::Cards, Result.Get(ERunSum::Choices));
	if (bDied) { Result.Reach(ERunPeak::ShortestRun, Last.Time); }
	return Result;
}
