#include "RushSim.h"

TArray<EHordeKind> RushRules::GetBosses()
{
	TArray<EHordeKind> Bosses;
	for (int32 Index = 0; Index < EnemyKinds::Num; ++Index)
	{
		if (EnemyKinds::IsBoss(static_cast<EHordeKind>(Index))) { Bosses.Add(static_cast<EHordeKind>(Index)); }
	}
	return Bosses;
}

void FRushSim::Start(const TArray<EHordeKind>& Bosses)
{
	*this = FRushSim();
	for (const EHordeKind Boss : Bosses) { Times.Add({ Boss, 0.f, false }); }
	if (Times.Num() > 0) { State = ERushState::Running; }
}

bool FRushSim::Step(float DeltaSeconds, const TArray<FRundeBosskamp>& Fights)
{
	if (State == ERushState::Cleared && !bEnded)
	{
		Since += DeltaSeconds;
		bEnded = Since >= RushRules::ClearedSeconds;
		return bEnded;
	}
	if (State != ERushState::Running) { return false; }
	for (int32 Index = 0; Index < FMath::Min(Times.Num(), Fights.Num()); ++Index)
	{
		Times[Index].Seconds = Fights[Index].To - Fights[Index].From;
		Times[Index].bDefeated = Fights[Index].bDefeated;
	}
	CardAge = GetDone() > Cards ? CardAge + DeltaSeconds : 0.f;
	if (GetDone() == Times.Num()) { State = ERushState::Cleared; }
	return false;
}

bool FRushSim::TakeCard(EHordeKind& OutBoss)
{
	if (State != ERushState::Running || CardAge < RushRules::CardDelay) { return false; }
	OutBoss = Times[Cards].Boss;
	++Cards;
	CardAge = 0.f;
	return true;
}

void FRushSim::Fail()
{
	if (State == ERushState::Running) { State = ERushState::Failed; }
	bEnded = true;
}

int32 FRushSim::GetDone() const
{
	int32 Done = 0;
	for (const FRushTime& Time : Times) { Done += Time.bDefeated ? 1 : 0; }
	return Done;
}

float FRushSim::GetTotal() const
{
	float Total = 0.f;
	for (const FRushTime& Time : Times) { Total += Time.Seconds; }
	return Total;
}
