#include "RushRecord.h"

namespace
{
	/** Ingen kamp varer et doegn. */
	constexpr float MostSeconds = 86400.f;

	bool IsRealTime(float Seconds) { return FMath::IsFinite(Seconds) && Seconds > 0.f && Seconds <= MostSeconds; }
}

bool FRushRecord::Add(const TArray<FRushWin>& Wins, bool bCleared, FName Figure)
{
	float Total = 0.f;
	for (const FRushWin& Win : Wins)
	{
		Improve(Win.Boss, Win.Seconds);
		Total += Win.Seconds;
	}
	return bCleared && Improve(Total, Wins.Num(), Figure);
}

void FRushRecord::Merge(const FRushRecord& Other)
{
	for (const TPair<FName, float>& Time : Other.Times) { Improve(Time.Key, Time.Value); }
	Improve(Other.Best, Other.Bosses, Other.Character);
}

void FRushRecord::Limit()
{
	const TMap<FName, float> Read = Times;
	Times.Reset();
	for (const TPair<FName, float>& Time : Read) { Improve(Time.Key, Time.Value); }
	if (IsRealTime(Best) && Bosses > 0) { return; }
	Best = 0.f;
	Bosses = 0;
	Character = FName();
}

bool FRushRecord::Improve(float Seconds, int32 Count, FName Figure)
{
	if (!IsRealTime(Seconds) || Count <= 0 || Count < Bosses || (Count == Bosses && Seconds >= Best)) { return false; }
	Best = Seconds;
	Bosses = Count;
	Character = Figure;
	return true;
}

void FRushRecord::Improve(FName Boss, float Seconds)
{
	if (Boss.IsNone() || !IsRealTime(Seconds)) { return; }
	float& Time = Times.FindOrAdd(Boss);
	if (Time <= 0.f || Seconds < Time) { Time = Seconds; }
}
