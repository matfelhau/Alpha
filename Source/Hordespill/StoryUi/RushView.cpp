#include "RushView.h"

#include "../Fiender/EnemyText.h"
#include "../Records/RecordBook.h"
#include "../Story/RushResult.h"
#include "StoryText.h"

FRushView FRushView::Make(const TArray<EHordeKind>& Met, const FRushRecord& Record)
{
	FRushView View;
	View.Best = Record.Best;
	for (const EHordeKind Boss : RushRules::GetBosses())
	{
		const FName Key = RecordRules::GetKey(Boss);
		const bool bMet = Met.Contains(Boss);
		View.Bosses.Add({ Key, bMet ? FString(EnemyText::GetName(Boss)) : FString(StoryText::NotKnown), Record.GetTime(Key), bMet });
	}
	return View;
}

FString FRushDoneRow::GetLine() const
{
	if (!bDefeated) { return Seconds > 0.f ? StoryText::NotDefeated : StoryText::NotReached; }
	return IsBest() ? FString(StoryText::NewBest) : StoryText::Best(Before);
}

FRushDoneView FRushDoneView::Make(const FRushResult& Result, int32 Earned)
{
	FRushDoneView View;
	View.Total = Result.Total;
	View.bCleared = Result.bCleared;
	View.bNewBest = Result.bNewBest;
	View.Starlight = Earned;
	// En runde mot faerre bosser kan ikke sammenlignes.
	View.Before = Result.Before.Bosses == Result.Times.Num() ? Result.Before.Best : 0.f;
	for (const FRushTime& Time : Result.Times)
	{
		const FName Key = RecordRules::GetKey(Time.Boss);
		View.Rows.Add({ Key, EnemyText::GetName(Time.Boss), Time.Seconds, Result.Before.GetTime(Key), Time.bDefeated });
	}
	return View;
}

int32 FRushDoneView::CountDefeated() const
{
	int32 Count = 0;
	for (const FRushDoneRow& Row : Rows) { Count += Row.bDefeated ? 1 : 0; }
	return Count;
}

FString FRushDoneView::GetTitle() const { return bCleared ? FString(StoryText::EveryBoss) : StoryText::BossesDefeated(CountDefeated(), Rows.Num()); }

FString FRushDoneView::GetTotalLine() const
{
	if (!bCleared) { return StoryText::DefeatThemAll; }
	if (bNewBest) { return StoryText::NewBestRun; }
	return Before > 0.f ? StoryText::Best(Before) : FString();
}

FRushRunView FRushRunView::Make(const FRushSim& Sim)
{
	FRushRunView View;
	const TArray<FRushTime>& Times = Sim.GetTimes();
	// Den som kjempes naa, eller den neste, er alltid med.
	const int32 First = FMath::Clamp(Sim.GetDone() - MostRows + 2, 0, FMath::Max(0, Times.Num() - MostRows));
	for (int32 Index = First; Index < FMath::Min(Times.Num(), First + MostRows); ++Index)
	{
		const FRushTime& Time = Times[Index];
		View.Rows.Add({ EnemyText::GetName(Time.Boss), Time.Seconds, Time.bDefeated ? ERushRow::Defeated : Time.Seconds > 0.f ? ERushRow::Fighting : ERushRow::Waiting });
	}
	return View;
}
