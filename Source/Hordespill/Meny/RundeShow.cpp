#include "RundeShow.h"

TArray<int32> FStjernehaug::GetBunches(int32 Reward, float Seconds, const TArray<float>& BossTimes)
{
	TArray<int32> Bunches;
	if (Reward <= 0) { return Bunches; }
	TArray<float> Times = BossTimes;
	Times.Sort();
	int32 Given = 0;
	for (const float Time : Times)
	{
		const int32 Earned = Seconds > 0.f ? FMath::FloorToInt32(Reward * FMath::Clamp(Time / Seconds, 0.f, 1.f)) : 0;
		if (Earned <= Given) { continue; }
		Bunches.Add(Earned - Given);
		Given = Earned;
	}
	if (Given < Reward) { Bunches.Add(Reward - Given); }
	return Bunches;
}

void FStjernehaug::Start(const TArray<int32>& Bunches)
{
	Stars.Reset();
	Counted.Reset();
	Total = 0;
	Length = 0.f;
	for (const int32 Bunch : Bunches) { Total += FMath::Max(0, Bunch); }
	if (Total <= 0) { return; }

	const int32 Shown = FMath::Min(Total, MaxStars);
	// Alle stjernene faller paa omtrent like lang tid, enten de er faa eller mange.
	const float Gap = FMath::Min(0.09f, 1.6f / Shown);
	const float Pause = FMath::Min(0.3f, 0.9f / Bunches.Num());
	float Next = 0.25f;
	int32 Done = 0;
	for (int32 Index = 0; Index < Bunches.Num(); ++Index)
	{
		const int32 Amount = FMath::Max(0, Bunches[Index]);
		if (Amount == 0) { continue; }
		// Avrundes etter summen til naa, saa bunkene til sammen blir Shown.
		const int32 First = Stars.Num();
		const int32 Count = FMath::Max(First + 1, FMath::RoundToInt32(static_cast<double>(Shown) * (Done + Amount) / Total)) - First;
		const float Wide = 1.f / Bunches.Num();
		const float Middle = -1.f + Wide * (2 * Index + 1);
		for (int32 Star = 0; Star < Count; ++Star)
		{
			FStar& New = Stars.AddDefaulted_GetRef();
			// En trekant som fylles nedenfra. Det gyldne snittet sprer dem jevnt bortover uten aa trekke tilfeldige tall.
			const float High = 1.f - FMath::Sqrt(1.f - (Star + 0.5f) / Count);
			const float Along = 2.f * FMath::Frac(0.618034f * (Star + 1)) - 1.f;
			New.Place = FVector2f(Middle + Wide * 0.92f * Along * (1.f - High), High * FMath::Sqrt(static_cast<float>(Count) / Shown));
			New.Start = Next;
			New.Turn = 2.399963f * (First + Star);
			Next += Gap;
			Counted.Add(Done + FMath::RoundToInt32(static_cast<double>(Amount) * (Star + 1) / Count));
		}
		Done += Amount;
		Next += Pause;
	}
	Length = Stars.Last().Start + FallSeconds + RestSeconds;
}

int32 FStjernehaug::GetCounted(float Time) const
{
	int32 Sum = 0;
	for (int32 Index = 0; Index < Stars.Num() && Stars[Index].Start + FallSeconds <= Time; ++Index) { Sum = Counted[Index]; }
	return Sum;
}

ERundeScene FRundeShow::FindNext(ERundeScene After) const
{
	const bool bWanted[] = { bRecordWanted, Stars.GetStars().Num() > 0, bUnlockedWanted };
	for (int32 Index = static_cast<int32>(After) + 1; Index < static_cast<int32>(ERundeScene::None); ++Index)
	{
		if (bWanted[Index]) { return static_cast<ERundeScene>(Index); }
	}
	return ERundeScene::None;
}

void FRundeShow::Start(bool bRecord, const TArray<int32>& Bunches, bool bUnlocked)
{
	Stars.Start(Bunches);
	bRecordWanted = bRecord;
	bUnlockedWanted = bUnlocked;
	Scene = bRecord ? ERundeScene::Record : FindNext(ERundeScene::Record);
	Time = Total = 0.f;
}

void FRundeShow::Tick(float DeltaSeconds)
{
	if (!IsOn()) { return; }
	Time += DeltaSeconds;
	Total += DeltaSeconds;
	if (Time < GetLength()) { return; }
	Time = 0.f;
	Scene = FindNext(Scene);
}

bool FRundeShow::Press()
{
	if (!IsOn()) { return false; }
	if (Total >= DeafSeconds) { Scene = ERundeScene::None; }
	return true;
}

float FRundeShow::GetShown() const
{
	return IsOn() ? FMath::Clamp(FMath::Min(Time, GetLength() - Time) / 0.3f, 0.f, 1.f) : 0.f;
}

float FRundeShow::GetCover() const
{
	return !IsOn() ? 0.f : FindNext(Scene) == ERundeScene::None ? FMath::Clamp((GetLength() - Time) / 0.3f, 0.f, 1.f) : 1.f;
}
