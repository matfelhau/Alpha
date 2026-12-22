#include "RundeLogg.h"

void FRundeLogg::Reset()
{
	const float Previous = bFinished ? Time : PreviousTime;
	*this = FRundeLogg();
	PreviousTime = Previous;
}

void FRundeLogg::Update(float InTime, int32 InKills, const FVector2f& Place, const FString& LivingBoss)
{
	if (bFinished) { return; }
	// Drapene som var talt foer steget var ute, hoerer til det.
	while ((KillsAt.Num() + 1) * Step <= InTime) { KillsAt.Add(Kills); }
	Time = InTime;
	Kills = InKills;

	if (bHasPlace) { Distance += FVector2f::Distance(LastPlace, Place); }
	LastPlace = Place;
	bHasPlace = true;

	const bool bAlive = !LivingBoss.IsEmpty();
	if (bAlive && bBossAlive && Bosses.Last().Name != LivingBoss)
	{
		// To bosser: den foerste falt, og kampen fortsetter mot den andre.
		Bosses.Last().To = Time;
		Bosses.Last().bDefeated = true;
		bBossAlive = false;
	}
	if (bAlive && !bBossAlive) { Bosses.Add({ LivingBoss, Time, Time, false }); }
	if (bBossAlive)
	{
		Bosses.Last().To = Time;
		Bosses.Last().bDefeated = !bAlive;
	}
	bBossAlive = bAlive;
}

void FRundeLogg::Finish(float InTime, int32 InKills)
{
	if (bFinished) { return; }
	Time = InTime;
	Kills = InKills;
	if (bBossAlive) { Bosses.Last().To = Time; }
	bFinished = true;
}

TArray<FRundeStolpe> FRundeLogg::GetKills(int32 MaxCount) const
{
	TArray<FRundeStolpe> Bars;
	if (Time <= 0.f || MaxCount <= 0) { return Bars; }
	const int32 Merge = FMath::Max(1, FMath::CeilToInt32(Time / Step / MaxCount));
	const float Wide = Merge * Step;
	int32 Before = 0;
	for (float From = 0.f; From < Time; From += Wide)
	{
		const int32 Last = (Bars.Num() + 1) * Merge - 1;
		const bool bWhole = KillsAt.IsValidIndex(Last) && From + Wide <= Time;
		const int32 After = bWhole ? KillsAt[Last] : Kills;
		Bars.Add({ From, FMath::Min(From + Wide, Time), After - Before });
		Before = After;
	}
	// En kort rest ville gitt et tilfeldig utslag, saa den slaas sammen med stolpen foer.
	if (Bars.Num() > 1 && Bars.Last().To - Bars.Last().From < Wide * 0.5f)
	{
		const FRundeStolpe Rest = Bars.Pop();
		Bars.Last().To = Rest.To;
		Bars.Last().Kills += Rest.Kills;
	}
	// Det siste steget kan slutte akkurat naar runden gjoer det, foer de siste drapene er talt.
	Bars.Last().Kills += Kills - Before;
	return Bars;
}
