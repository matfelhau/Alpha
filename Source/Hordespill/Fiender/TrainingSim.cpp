#include "TrainingSim.h"

#include "../HordeSim.h"

namespace TrainingPriv
{
	constexpr int32 Counts[] = { 0, 1, 5, 10, 20, 40, 80, 150, 300 };
	constexpr int32 Levels[] = { 1, 5, 10, 15, 20, 30 };
	constexpr EHordeKind Enemies[] = { EHordeKind::Gloamling, EHordeKind::Skitter, EHordeKind::Thornback, EHordeKind::Lancer, EHordeKind::Lampwisp };
	constexpr EHordeKind Bosses[] = { EHordeKind::Count, EHordeKind::Bellwether, EHordeKind::MotherLantern };

	/** Neste tall i listen etter Value. */
	template <int32 Num>
	int32 Move(const int32 (&Values)[Num], int32 Value, int32 Step)
	{
		if (Step > 0)
		{
			for (const int32 Each : Values) { if (Each > Value) { return Each; } }
			return Values[Num - 1];
		}
		for (int32 Index = Num - 1; Index >= 0; --Index) { if (Values[Index] < Value) { return Values[Index]; } }
		return Values[0];
	}

	template <int32 Num>
	EHordeKind Turn(const EHordeKind (&Kinds)[Num], EHordeKind Kind, int32 Step)
	{
		int32 Now = 0;
		for (int32 Index = 0; Index < Num; ++Index) { if (Kinds[Index] == Kind) { Now = Index; } }
		return Kinds[(Now + (Step > 0 ? 1 : Num - 1)) % Num];
	}
}

void FTrainingSetup::Change(ERow Row, int32 Step)
{
	using namespace TrainingPriv;
	if (Step == 0) { return; }
	switch (Row)
	{
	case ERow::Enemy: Enemy = Turn(Enemies, Enemy, Step); break;
	// Fra tallet som vises, saa et trykk alltid synes. Paa taket skjer det ikke noe.
	case ERow::Count: if (Step < 0 || GetCount() == Count) { Count = Move(Counts, GetCount(), Step); } break;
	case ERow::Boss: Boss = Turn(Bosses, Boss, Step); break;
	case ERow::Level: Level = Move(Levels, Level, Step); break;
	default: break;
	}
}

void FDamageRate::Step(float DeltaSeconds, double Total)
{
	const float Done = static_cast<float>(FMath::Max(0.0, Total - Last));
	Last = Total;
	Age += DeltaSeconds;
	for (int32 Moves = 0; Age >= Length; ++Moves)
	{
		Age -= Length;
		// Etter et langt hakk er alt gammelt uansett.
		if (Moves >= Num) { continue; }
		Now = (Now + 1) % Num;
		Parts[Now] = 0.f;
	}
	Parts[Now] += Done;
	if (Since > 0.f || Done > 0.f) { Since += DeltaSeconds; }
}

float FDamageRate::Get() const
{
	float Sum = 0.f;
	for (const float Part : Parts) { Sum += Part; }
	return Sum / FMath::Clamp(Since, 1.f, Window);
}

void FTrainingSim::Reset(const FTrainingSetup& InSetup, int32 Seed)
{
	Setup = InSetup;
	Random.Initialize(Seed);
	Rate.Reset();
	bFilled = false;
	Due = 0.f;
}

FVector2f FTrainingSim::PickPoint(const FVector2f& Player)
{
	const float Limit = Hordespill::ArenaHalfSize - EnemyKinds::Get(Setup.Enemy).Radius;
	for (int32 Try = 0; Try < 16; ++Try)
	{
		const float Angle = static_cast<float>(Random.FRandRange(0.f, UE_TWO_PI));
		const float Distance = static_cast<float>(Random.FRandRange(NearDistance, FarDistance));
		const FVector2f Point = Player + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Distance;
		if (FMath::Abs(Point.X) <= Limit && FMath::Abs(Point.Y) <= Limit) { return Point; }
	}
	// Mot midten er det alltid plass, ogsaa fra et hjoerne.
	const float Away = Player.Size();
	return Away > 1.f ? Player - Player * (NearDistance / Away) : FVector2f(NearDistance, 0.f);
}

void FTrainingSim::Step(float DeltaSeconds, const FVector2f& Player, FHordeSim& Sim)
{
	double Total = 0.0;
	for (int32 Source = 0; Source < static_cast<int32>(EHordeDamage::Count); ++Source) { Total += Sim.GetDamageDone(static_cast<EHordeDamage>(Source)); }
	Rate.Step(DeltaSeconds, Total);

	const int32 Wanted = Setup.GetCount();
	const int32 Missing = Wanted - Sim.GetAliveCount(Setup.Enemy);
	if (Missing <= 0) { bFilled = true; Due = 0.f; return; }
	Due = bFilled ? Due + DeltaSeconds * static_cast<float>(Wanted) / RefillTime : static_cast<float>(Missing);
	const int32 Coming = FMath::Min(Missing, FMath::FloorToInt(Due));
	for (int32 Index = 0; Index < Coming; ++Index)
	{
		// Fullt fordi noen fortsatt holder paa aa falle. Da kommer den i en av de neste rutene.
		if (!Sim.AddEnemy(PickPoint(Player), Setup.Enemy)) { break; }
		Due -= 1.f;
	}
	bFilled = true;
}
