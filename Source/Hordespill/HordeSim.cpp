#include "HordeSim.h"

#include "EchoRules.h"
#include "InkedRules.h"
#include "ScrapSim.h"
#include "SoakedRules.h"

namespace
{
	constexpr float SimMaxFrameTime = 0.1f;
	// Horden er stilt inn for steg paa 1/300 s, bildefrekvensen spillet ble godkjent med. Lengre bilder deles opp.
	constexpr float SimMaxSubStep = 1.f / 300.f;
	constexpr float SimSteerRate = 8.f;
	constexpr float SimPushDecay = 8.f;
	constexpr float SimMaxPush = 1400.f;
	constexpr float SimStunTime = 0.14f;
	constexpr float SimFlashTime = 0.13f;
	// Styrke og lengste steg per SimMaxSubStep. Kortere steg faar tilsvarende mindre.
	constexpr float SimSeparationStrength = 0.3f;
	constexpr float SimMaxSeparationStep = 14.f;
	/** Saa langt en stor fiende skyves ut av spilleren per SimMaxSubStep. */
	constexpr float SimMaxLargeStep = 5.f;
	constexpr float SimTouchMargin = 10.f;
	constexpr int32 SimMaxRunAlive = 1500;
	constexpr int32 SimMaxSpawnPerUpdate = 40;
	/** Grupper slipper til selv om horden er full, ellers forsvinner monstrene naar det staar paa som verst. */
	constexpr int32 SimGroupRoom = 40;

	/** Naar et monster dukker opp foerste gang, og hvor ofte grupper av det kommer. */
	struct FSimGroupPlan
	{
		EHordeKind Kind;
		float Start;
		/** Antall i den foerste gruppen, og i de neste. */
		int32 First, Least, Most;
		/** Sekunder mellom gruppene i starten, og etter SimPlanGrowth. */
		float Pause, LeastPause;
		/** Andel av en fast, blandet bestand. */
		float Share;
	};
	constexpr float SimPlanGrowth = 480.f;
	constexpr FSimGroupPlan SimGroupPlans[] = {
		{ EHordeKind::Skitter, 40.f, 12, 8, 14, 15.f, 6.f, 0.14f },
		{ EHordeKind::Thornback, 75.f, 2, 1, 1, 15.f, 8.f, 0.016f },
		{ EHordeKind::Lancer, 105.f, 2, 1, 2, 14.f, 7.f, 0.016f },
		{ EHordeKind::Lampwisp, 140.f, 3, 1, 2, 15.f, 8.f, 0.016f },
	};

	/** Lengden, og retningen i Direction. Fallback brukes naar vektoren er null. */
	float SimSplitLength(const FVector2f& Vector, const FVector2f& Fallback, FVector2f& Direction)
	{
		const float Length = FMath::Sqrt(Vector.X * Vector.X + Vector.Y * Vector.Y);
		Direction = Length > 0.001f ? Vector / Length : Fallback;
		return Length;
	}

	FVector2f SimAngleToVector(float Radians)
	{
		return FVector2f(FMath::Cos(Radians), FMath::Sin(Radians));
	}
}

FHordeSim::FHordeSim(int32 Seed)
{
	Reset(Seed);
}

void FHordeSim::Reset(int32 Seed)
{
	Random.Initialize(Seed);
	Positions.Reset();
	Velocities.Reset();
	Pushes.Reset();
	Radii.Reset();
	States.Reset();
	Effects.Reset();
	StruckWaves.Reset();
	StruckEchoes.Reset();
	Reactions.Reset();
	InkPool = 0.f;
	InkClock = 0.f;
	ClearLure();
	PendingFlames.Reset();
	PendingBursts.Reset();
	ClearAwakeningEvents();
	Marks.Reset();
	EffectStrength = 1.f;
	ReactionStrength.Reset();
	Strength = FHordeStrength();
	Pace = 1.f;
	PendingWaves.Reset();
	Dying.Reset();
	Deaths.Reset();
	// Lave plasser deles ut foerst, saa tegningen slipper aa oppdatere hele bufferet.
	for (int32 Kind = 0; Kind < EnemyKinds::Num; ++Kind)
	{
		const int32 First = EnemyKinds::FirstSlot(static_cast<EHordeKind>(Kind));
		FreeSlots[Kind].Reset(EnemyKinds::Stats[Kind].Slots);
		for (int32 Slot = First + EnemyKinds::Stats[Kind].Slots - 1; Slot >= First; --Slot) { FreeSlots[Kind].Add(Slot); }
		AliveByKind[Kind] = 0;
	}
	AliveCount = 0;
	KillCount = 0;
	for (double& Done : DamageDone) { Done = 0.0; }
	BiggestHit = 0.f;
	SpawnCurveRead = 0;
	SpawnDue = 0.f;
	SpawnScale = 1.f;
	LastSpawnTime = 0.f;
	for (const FSimGroupPlan& Plan : SimGroupPlans)
	{
		NextGroup[static_cast<int32>(Plan.Kind)] = Plan.Start;
		bIntroduced[static_cast<int32>(Plan.Kind)] = false;
	}
	ClumpLeft = 0;
	ClumpAngle = 0.f;
	Clock = 0.f;
	bGridDirty = true;
}

// --- Bestand ---

bool FHordeSim::HasRunRoom() const { return AliveCount < SimMaxRunAlive; }

bool FHordeSim::AddEnemy(const FVector2f& Position, EHordeKind Kind)
{
	const FHordeKindStats& Stats = EnemyKinds::Get(Kind);
	TArray<int32>& Slots = FreeSlots[static_cast<int32>(Kind)];
	if (Positions.Num() >= Hordespill::MaxEnemies) { RemoveDead(); }
	if (Positions.Num() >= Hordespill::MaxEnemies || Slots.Num() == 0 || GetAliveCount(Kind) >= Stats.MaxAlive) { return false; }

	const float Radius = Stats.Radius * (EnemyKinds::IsBoss(Kind) ? 1.f : static_cast<float>(Random.FRandRange(MinSize, MaxSize)));
	const float Limit = Hordespill::ArenaHalfSize - Radius;

	FHordeEnemyState State;
	State.Kind = Kind;
	State.MaxHealth = Stats.Health * (EnemyKinds::IsBoss(Kind) ? 1.f : Strength.Health);
	State.Health = State.MaxHealth;
	State.Variation = Random.FRand();
	State.SpeedScale = static_cast<float>(Random.FRandRange(0.85, 1.15));
	State.Phase = Random.FRand();
	State.Facing = SimAngleToVector(State.Variation * UE_TWO_PI);
	State.Slot = Slots.Pop(EAllowShrinking::No);
	State.Id = ++LastId;

	Positions.Add(FVector2f(FMath::Clamp(Position.X, -Limit, Limit), FMath::Clamp(Position.Y, -Limit, Limit)));
	Velocities.Add(FVector2f(0.f, 0.f));
	Pushes.Add(FVector2f(0.f, 0.f));
	Radii.Add(Radius);
	States.Add(State);
	Effects.AddDefaulted();
	++AliveCount;
	++AliveByKind[static_cast<int32>(Kind)];
	bGridDirty = true;
	return true;
}

void FHordeSim::ReleaseSlot(int32 Slot, EHordeKind Kind)
{
	if (Slot != INDEX_NONE) { FreeSlots[static_cast<int32>(Kind)].Add(Slot); }
}

void FHordeSim::RemoveDead()
{
	for (int32 Index = States.Num() - 1; Index >= 0; --Index)
	{
		if (States[Index].Health > 0.f) { continue; }
		Positions.RemoveAtSwap(Index, EAllowShrinking::No);
		Velocities.RemoveAtSwap(Index, EAllowShrinking::No);
		Pushes.RemoveAtSwap(Index, EAllowShrinking::No);
		Radii.RemoveAtSwap(Index, EAllowShrinking::No);
		States.RemoveAtSwap(Index, EAllowShrinking::No);
		Effects.RemoveAtSwap(Index, EAllowShrinking::No);
		bGridDirty = true;
	}
}

FVector2f FHordeSim::PickSpawnPoint(const FVector2f& PlayerPosition)
{
	const float Limit = Hordespill::ArenaHalfSize - MaxRadius;
	// Smaa flokker fra samme kant gir mer liv enn jevn stroem.
	if (ClumpLeft <= 0)
	{
		ClumpLeft = Random.RandRange(5, 12);
		ClumpAngle = Random.FRand() * UE_TWO_PI;
	}
	--ClumpLeft;
	for (int32 Try = 0; Try < 32; ++Try)
	{
		const float Angle = Try == 0 ? ClumpAngle + (Random.FRand() - 0.5f) * 0.7f : Random.FRand() * UE_TWO_PI;
		const float Distance = static_cast<float>(Random.FRandRange(SpawnMinDistance, SpawnMaxDistance));
		const FVector2f Point = PlayerPosition + SimAngleToVector(Angle) * Distance;
		if (FMath::Abs(Point.X) <= Limit && FMath::Abs(Point.Y) <= Limit)
		{
			// Flokken blir vaerende paa en side som faktisk har plass.
			ClumpAngle = Angle;
			return Point;
		}
	}
	// Mot midten er det alltid plass, ogsaa fra et hjoerne.
	FVector2f Inward;
	SimSplitLength(FVector2f(0.f, 0.f) - PlayerPosition, FVector2f(1.f, 0.f), Inward);
	return PlayerPosition + Inward * (SpawnMinDistance + 100.f);
}

int32 FHordeSim::SpawnedByTime(float RunTime)
{
	const float T = FMath::Max(0.f, RunTime);
	// 25 fiender de foerste 3 sekundene.
	const float Intro = FMath::Min(1.f, T / 3.f);
	const float Opening = 25.f * Intro * (2.f - Intro);
	// Integralet av takten (1 + 0.04 t) * (1 + 0.6 sin(w t)): jevn vekst med en boelgetopp hvert 25. sekund.
	constexpr float W = UE_TWO_PI / 25.f;
	const float Steady = T + 0.02f * T * T;
	const float Waves = 0.6f * ((1.f - (1.f + 0.04f * T) * FMath::Cos(W * T)) / W + 0.04f * FMath::Sin(W * T) / (W * W));
	return FMath::FloorToInt(FMath::Min(Opening + Steady + Waves, 1000000.f));
}

void FHordeSim::UpdateSpawning(float RunTime, const FVector2f& PlayerPosition)
{
	const int32 Target = SpawnedByTime(RunTime);
	SpawnDue += static_cast<float>(Target - SpawnCurveRead) * SpawnScale;
	SpawnCurveRead = Target;

	const float Elapsed = FMath::Max(0.f, RunTime - LastSpawnTime);
	LastSpawnTime = RunTime;
	for (const FSimGroupPlan& Plan : SimGroupPlans)
	{
		float& Next = NextGroup[static_cast<int32>(Plan.Kind)];
		// Tiden til neste gruppe gaar saktere naar stroemmen er dempet, saa ingenting hopes opp.
		Next += Elapsed * (1.f - SpawnScale);
		while (RunTime >= Next && SpawnScale > 0.f)
		{
			bool& bKnown = bIntroduced[static_cast<int32>(Plan.Kind)];
			SpawnGroup(Plan.Kind, bKnown ? Random.RandRange(Plan.Least, Plan.Most) : Plan.First, PlayerPosition);
			bKnown = true;
			Next += FMath::Lerp(Plan.Pause, Plan.LeastPause, FMath::Clamp((Next - Plan.Start) / SimPlanGrowth, 0.f, 1.f));
		}
	}

	for (int32 Count = FMath::Min(FMath::FloorToInt(SpawnDue), SimMaxSpawnPerUpdate); Count > 0; --Count)
	{
		// Fullt: hopp over dem i stedet for aa spare dem opp til en plutselig flom.
		if (AliveCount >= SimMaxRunAlive || !AddEnemy(PickSpawnPoint(PlayerPosition)))
		{
			SpawnDue = 0.f;
			return;
		}
		SpawnDue -= 1.f;
	}
}

void FHordeSim::SpawnGroup(EHordeKind Kind, int32 Count, const FVector2f& PlayerPosition)
{
	const FVector2f Center = PickSpawnPoint(PlayerPosition);
	const float Spread = EnemyKinds::Get(Kind).Radius * 1.3f;
	for (int32 Index = 0; Index < Count && AliveCount < SimMaxRunAlive + SimGroupRoom; ++Index)
	{
		// Solsikkemoenster: tett, men uten at noen staar oppaa hverandre.
		const FVector2f Point = Center + SimAngleToVector(static_cast<float>(Index) * 2.4f) * (Spread * FMath::Sqrt(static_cast<float>(Index)));
		if (!AddEnemy(Point, Kind) && !AddEnemy(Point)) { return; }
		SpawnDue -= 1.f;
	}
}

void FHordeSim::SetPopulation(int32 Count, const FVector2f& PlayerPosition, bool bMixed)
{
	Count = FMath::Clamp(Count, 0, Hordespill::MaxEnemies);
	for (int32 Index = States.Num() - 1; Index >= 0 && AliveCount > Count; --Index)
	{
		FHordeEnemyState& State = States[Index];
		if (State.Health <= 0.f) { continue; }
		State.Health = 0.f;
		ReleaseSlot(State.Slot, State.Kind);
		State.Slot = INDEX_NONE;
		--AliveCount;
		--AliveByKind[static_cast<int32>(State.Kind)];
	}

	constexpr float MinPlayerDistance = 700.f;
	const float Limit = Hordespill::ArenaHalfSize - MaxRadius;
	while (AliveCount < Count)
	{
		FVector2f Point = PickSpawnPoint(PlayerPosition);
		for (int32 Try = 0; Try < 16; ++Try)
		{
			const FVector2f Candidate(static_cast<float>(Random.FRandRange(-Limit, Limit)), static_cast<float>(Random.FRandRange(-Limit, Limit)));
			if (FVector2f::DistSquared(Candidate, PlayerPosition) >= MinPlayerDistance * MinPlayerDistance)
			{
				Point = Candidate;
				break;
			}
		}
		EHordeKind Kind = EHordeKind::Gloamling;
		for (const FSimGroupPlan& Plan : SimGroupPlans)
		{
			const int32 Wanted = FMath::Min(FMath::RoundToInt(static_cast<float>(Count) * Plan.Share), EnemyKinds::Get(Plan.Kind).MaxAlive);
			if (bMixed && GetAliveCount(Plan.Kind) < Wanted) { Kind = Plan.Kind; }
		}
		if (!AddEnemy(Point, Kind) && !AddEnemy(Point)) { break; }
	}
}

// --- Rutenett ---

void FHordeSim::VisitCrowd(TFunctionRef<void(const FVector2f&, int32)> Visit) const
{
	EnsureGrid();
	for (int32 Y = 0; Y < GridWidth; ++Y)
	{
		for (int32 X = 0; X < GridWidth; ++X)
		{
			const int32 Cell = Y * GridWidth + X;
			const int32 Count = CellStart[Cell + 1] - CellStart[Cell];
			if (Count > 0) { Visit(FVector2f((X + 0.5f) * CellSize - Hordespill::ArenaHalfSize, (Y + 0.5f) * CellSize - Hordespill::ArenaHalfSize), Count); }
		}
	}
	for (const int32 Index : LargeItems)
	{
		if (IsAlive(Index)) { Visit(Positions[Index], 1); }
	}
}

int32 FHordeSim::CellCoord(float Value)
{
	return FMath::Clamp(FMath::FloorToInt((Value + Hordespill::ArenaHalfSize) / CellSize), 0, GridWidth - 1);
}

void FHordeSim::EnsureGrid() const
{
	if (!bGridDirty) { return; }
	bGridDirty = false;

	const int32 Total = Positions.Num();
	LargeItems.Reset();
	for (int32 Index = 0; Index < Total; ++Index)
	{
		if (EnemyKinds::IsLarge(States[Index].Kind)) { LargeItems.Add(Index); }
	}
	CellNearLarge.Reset();
	CellNearLarge.SetNumZeroed(GridWidth * GridWidth, EAllowShrinking::No);
	for (const int32 Index : LargeItems)
	{
		const FVector2f& Position = Positions[Index];
		const float Reach = Radii[Index] + MaxRadius;
		const int32 MaxX = CellCoord(Position.X + Reach);
		const int32 MaxY = CellCoord(Position.Y + Reach);
		for (int32 Y = CellCoord(Position.Y - Reach); Y <= MaxY; ++Y)
		{
			for (int32 X = CellCoord(Position.X - Reach); X <= MaxX; ++X) { CellNearLarge[Y * GridWidth + X] = 1; }
		}
	}
	const int32 Count = Total - LargeItems.Num();
	CellStart.Reset();
	CellStart.SetNumZeroed(GridWidth * GridWidth + 1, EAllowShrinking::No);
	CellItems.SetNumUninitialized(Count, EAllowShrinking::No);
	CellPositions.SetNumUninitialized(Count, EAllowShrinking::No);
	CellRadii.SetNumUninitialized(Count, EAllowShrinking::No);

	for (int32 Index = 0; Index < Total; ++Index)
	{
		if (EnemyKinds::IsLarge(States[Index].Kind)) { continue; }
		const FVector2f& Position = Positions[Index];
		++CellStart[CellCoord(Position.Y) * GridWidth + CellCoord(Position.X) + 1];
	}
	for (int32 Cell = 1; Cell < CellStart.Num(); ++Cell) { CellStart[Cell] += CellStart[Cell - 1]; }

	CellCursor = CellStart;
	for (int32 Index = 0; Index < Total; ++Index)
	{
		if (EnemyKinds::IsLarge(States[Index].Kind)) { continue; }
		const FVector2f& Position = Positions[Index];
		const int32 Place = CellCursor[CellCoord(Position.Y) * GridWidth + CellCoord(Position.X)]++;
		CellItems[Place] = Index;
		CellPositions[Place] = Position;
		CellRadii[Place] = Radii[Index];
	}
}

int32 FHordeSim::CountCrushedBeyond(int32 Index) const
{
	const FVector2f& Position = OldPositions[Index];
	const float Radius = Radii[Index];
	int32 Count = 0;
	auto Check = [&](int32 Other, const FVector2f& Place, float OtherRadius)
	{
		const float Reach = (Radius + OtherRadius) * CrushedRules::NeighbourReach;
		if (Other != Index && FVector2f::DistSquared(Position, Place) < Reach * Reach && Effects[Other].Crush > 0.f) { ++Count; }
	};
	for (const int32 Other : LargeItems) { Check(Other, OldPositions[Other], Radii[Other]); }

	const float Furthest = (Radius + MaxRadius) * CrushedRules::NeighbourReach;
	const int32 MidX = CellCoord(Position.X);
	const int32 MidY = CellCoord(Position.Y);
	const int32 MinX = CellCoord(Position.X - Furthest);
	const int32 MaxX = CellCoord(Position.X + Furthest);
	const int32 MinY = CellCoord(Position.Y - Furthest);
	const int32 MaxY = CellCoord(Position.Y + Furthest);
	if (MinX >= MidX - 1 && MaxX <= MidX + 1 && MinY >= MidY - 1 && MaxY <= MidY + 1) { return Count; }
	for (int32 Y = MinY; Y <= MaxY; ++Y)
	{
		for (int32 X = MinX; X <= MaxX; ++X)
		{
			if (FMath::Abs(X - MidX) <= 1 && FMath::Abs(Y - MidY) <= 1) { continue; }
			const int32 Cell = Y * GridWidth + X;
			for (int32 Place = CellStart[Cell]; Place < CellStart[Cell + 1]; ++Place) { Check(CellItems[Place], CellPositions[Place], CellRadii[Place]); }
		}
	}
	return Count;
}

int32 FHordeSim::FindNearest(const FVector2f& From, float Range, EHordeEffect Needs, EHordeEffect Lacks) const
{
	if (AliveCount == 0 || Range <= 0.f) { return INDEX_NONE; }
	EnsureGrid();

	const int32 CenterX = CellCoord(From.X);
	const int32 CenterY = CellCoord(From.Y);
	auto Fits = [this, Needs, Lacks](int32 Index) { return IsAlive(Index) && (Needs == EHordeEffect::None || HasEffect(Index, Needs)) && (Lacks == EHordeEffect::None || !HasEffect(Index, Lacks)); };
	int32 Best = INDEX_NONE;
	float BestDistance = Range;
	float BestSquared = Range * Range;

	for (const int32 Index : LargeItems)
	{
		const float Squared = FVector2f::DistSquared(Positions[Index], From);
		if (Squared <= BestSquared && Fits(Index))
		{
			Best = Index;
			BestSquared = Squared;
			BestDistance = FMath::Sqrt(Squared);
		}
	}

	// Ring for ring utover. Alt i ring R ligger minst (R - 1) ruter unna.
	for (int32 Ring = 0; Ring < GridWidth && (Ring - 1) * CellSize <= BestDistance; ++Ring)
	{
		const int32 MinY = FMath::Max(0, CenterY - Ring);
		const int32 MaxY = FMath::Min(GridWidth - 1, CenterY + Ring);
		for (int32 Y = MinY; Y <= MaxY; ++Y)
		{
			const bool bFullRow = Y == CenterY - Ring || Y == CenterY + Ring;
			const int32 StepX = bFullRow ? 1 : 2 * Ring;
			for (int32 X = CenterX - Ring; X <= CenterX + Ring; X += StepX)
			{
				if (X < 0 || X >= GridWidth) { continue; }
				const int32 Cell = Y * GridWidth + X;
				for (int32 Place = CellStart[Cell]; Place < CellStart[Cell + 1]; ++Place)
				{
					const float Squared = FVector2f::DistSquared(CellPositions[Place], From);
					if (Squared <= BestSquared && Fits(CellItems[Place]))
					{
						Best = CellItems[Place];
						BestSquared = Squared;
						BestDistance = FMath::Sqrt(Squared);
					}
				}
			}
		}
	}
	return Best;
}

void FHordeSim::VisitNear(const FVector2f& PlayerPosition, float Margin, TFunctionRef<void(int32, float)> Visit) const
{
	const float Touch = Hordespill::PlayerRadius + SimTouchMargin;
	ForEachInCircle(PlayerPosition, Touch + Margin, [&](int32 Index)
	{
		if (GetTouchDamage(Index) > 0.f) { Visit(Index, FVector2f::Distance(Positions[Index], PlayerPosition) - Touch - Radii[Index]); }
	});
}

int32 FHordeSim::FindTouching(const FVector2f& PlayerPosition) const
{
	if (AliveCount == 0) { return INDEX_NONE; }
	EnsureGrid();
	const float MaxReach = Hordespill::PlayerRadius + MaxRadius + SimTouchMargin;
	const int32 MinX = CellCoord(PlayerPosition.X - MaxReach);
	const int32 MaxX = CellCoord(PlayerPosition.X + MaxReach);
	const int32 MaxY = CellCoord(PlayerPosition.Y + MaxReach);
	int32 Best = INDEX_NONE;
	float BestSquared = 0.f;
	float BestDamage = 0.f;
	auto Check = [&](int32 Index)
	{
		// Hver fiende har sin egen rekkevidde, saa den naermeste er ikke alltid den som treffer.
		const float Reach = Hordespill::PlayerRadius + Radii[Index] + SimTouchMargin;
		const float Squared = FVector2f::DistSquared(Positions[Index], PlayerPosition);
		if (Squared > Reach * Reach || !IsAlive(Index)) { return; }
		const float Damage = GetTouchDamage(Index);
		if (Best != INDEX_NONE && (Damage < BestDamage || (Damage == BestDamage && Squared >= BestSquared))) { return; }
		Best = Index;
		BestSquared = Squared;
		BestDamage = Damage;
	};
	for (int32 Y = CellCoord(PlayerPosition.Y - MaxReach); Y <= MaxY; ++Y)
	{
		const int32 RowEnd = CellStart[Y * GridWidth + MaxX + 1];
		for (int32 Place = CellStart[Y * GridWidth + MinX]; Place < RowEnd; ++Place) { Check(CellItems[Place]); }
	}
	for (const int32 Index : LargeItems) { Check(Index); }
	return Best;
}

FHordeSimHit FHordeSim::HitAlongSegment(const FVector2f& Start, const FVector2f& End, float Radius, float Damage, float Knockback, EHordeEffect Effect, EHordeDamage Source)
{
	FHordeSimHit Hit;
	if (AliveCount == 0) { return Hit; }
	EnsureGrid();

	const FVector2f Delta = End - Start;
	const float LengthSquared = Delta.SizeSquared();
	const float MaxReach = FMath::Max(0.f, Radius) + MaxRadius;
	const int32 MinX = CellCoord(FMath::Min(Start.X, End.X) - MaxReach);
	const int32 MaxX = CellCoord(FMath::Max(Start.X, End.X) + MaxReach);
	const int32 MinY = CellCoord(FMath::Min(Start.Y, End.Y) - MaxReach);
	const int32 MaxY = CellCoord(FMath::Max(Start.Y, End.Y) + MaxReach);

	int32 Best = INDEX_NONE;
	float BestTime = 2.f;
	float BestStartSquared = 0.f;
	auto Check = [&](int32 Index, const FVector2f& Position, float EnemyRadius)
	{
		// Sveipet sirkel mot sirkel: loes |ToStart + Delta * t| = Reach for minste t.
		const FVector2f ToStart = Start - Position;
		const float Reach = FMath::Max(0.f, Radius) + EnemyRadius;
		const float StartSquared = ToStart.SizeSquared();
		const float C = StartSquared - Reach * Reach;
		float Time = 0.f;
		if (C > 0.f)
		{
			const float B = ToStart.X * Delta.X + ToStart.Y * Delta.Y;
			if (B >= 0.f || LengthSquared < UE_SMALL_NUMBER) { return; }
			const float Discriminant = B * B - LengthSquared * C;
			if (Discriminant < 0.f) { return; }
			Time = (-B - FMath::Sqrt(Discriminant)) / LengthSquared;
			if (Time > 1.f) { return; }
		}
		const bool bEarlier = Time < BestTime || (Time == BestTime && StartSquared < BestStartSquared);
		if (bEarlier && IsAlive(Index))
		{
			Best = Index;
			BestTime = Time;
			BestStartSquared = StartSquared;
		}
	};
	for (int32 Y = MinY; Y <= MaxY; ++Y)
	{
		const int32 RowEnd = CellStart[Y * GridWidth + MaxX + 1];
		for (int32 Place = CellStart[Y * GridWidth + MinX]; Place < RowEnd; ++Place) { Check(CellItems[Place], CellPositions[Place], CellRadii[Place]); }
	}
	for (const int32 Index : LargeItems) { Check(Index, Positions[Index], Radii[Index]); }
	if (Best == INDEX_NONE) { return Hit; }

	Hit.bHit = true;
	Hit.Time = BestTime;
	Hit.EnemyPosition = Positions[Best];

	// Mest i kulas retning, litt bort fra treffpunktet.
	FVector2f Forward;
	FVector2f Away;
	SimSplitLength(Delta, FVector2f(0.f, 0.f), Forward);
	SimSplitLength(Positions[Best] - (Start + Delta * BestTime), Forward, Away);
	FVector2f PushDirection;
	SimSplitLength(Forward * 0.75f + Away * 0.25f, States[Best].Facing * -1.f, PushDirection);
	Hit.bKilled = Hurt(Best, PushDirection, Damage, Knockback, Effect, Source);
	return Hit;
}

template <typename VisitType>
void FHordeSim::ForEachInCircle(const FVector2f& Center, float Radius, VisitType Visit) const
{
	if (AliveCount == 0) { return; }
	EnsureGrid();
	auto Check = [&](int32 Index)
	{
		const float Reach = FMath::Max(0.f, Radius) + Radii[Index];
		if (IsAlive(Index) && FVector2f::DistSquared(Positions[Index], Center) <= Reach * Reach) { Visit(Index); }
	};
	const float MaxReach = FMath::Max(0.f, Radius) + MaxRadius;
	const int32 MinX = CellCoord(Center.X - MaxReach);
	const int32 MaxX = CellCoord(Center.X + MaxReach);
	const int32 MaxY = CellCoord(Center.Y + MaxReach);
	for (int32 Y = CellCoord(Center.Y - MaxReach); Y <= MaxY; ++Y)
	{
		const int32 RowEnd = CellStart[Y * GridWidth + MaxX + 1];
		for (int32 Place = CellStart[Y * GridWidth + MinX]; Place < RowEnd; ++Place) { Check(CellItems[Place]); }
	}
	for (const int32 Index : LargeItems) { Check(Index); }
}

void FHordeSim::HitInCircle(const FVector2f& Center, float Radius, float Damage, float Knockback, EHordeEffect Effect, TBitArray<>& Struck, TFunctionRef<void(const FHordeSimHit&)> OnHit, EHordeDamage Source)
{
	HitInCircle(Center, Radius, Damage, Knockback, Effect, Struck, [](const FVector2f&, float) { return true; }, OnHit, Source);
}

void FHordeSim::HitInCircle(const FVector2f& Center, float Radius, float Damage, float Knockback, EHordeEffect Effect, TBitArray<>& Struck, FReaches Reaches, TFunctionRef<void(const FHordeSimHit&)> OnHit, EHordeDamage Source)
{
	ForEachInCircle(Center, Radius, [&](int32 Index)
	{
		if (!Reaches(Positions[Index] - Center, Radii[Index])) { return; }
		const int32 Slot = States[Index].Slot;
		if (Struck[Slot]) { return; }
		Struck[Slot] = true;
		FVector2f Direction;
		SimSplitLength(Positions[Index] - Center, States[Index].Facing * -1.f, Direction);
		FHordeSimHit Hit;
		Hit.bHit = true;
		Hit.EnemyPosition = Positions[Index];
		Hit.Index = Index;
		Hit.bKilled = Hurt(Index, Direction, Damage, Knockback, Effect, Source);
		OnHit(Hit);
	});
}

bool FHordeSim::HasEffect(int32 Index, EHordeEffect Effect) const
{
	const FHordeEffects& On = Effects[Index];
	switch (Effect)
	{
	case EHordeEffect::None: break;
	case EHordeEffect::Burning: return On.Burn > 0.f;
	case EHordeEffect::Resonance: return On.Charges > 0;
	case EHordeEffect::Rooted: return On.Root > 0.f;
	case EHordeEffect::Soaked: return On.Soak > 0.f;
	case EHordeEffect::Echo: return On.Echo > 0.f;
	case EHordeEffect::Crushed: return On.Crush > 0.f;
	case EHordeEffect::Magnetized: return On.Magnet > 0.f;
	case EHordeEffect::Inked: return On.Ink > 0.f;
	}
	return false;
}

int32 FHordeSim::HitTrail(const FVector2f& Start, const FVector2f& End, float Radius, float Damage, float Interval, EHordeEffect Effect, EHordeDamage Source)
{
	int32 Hits = 0;
	const FVector2f Along = End - Start;
	const float LengthSquared = Along.SizeSquared();
	const FVector2f Middle = Start + Along * 0.5f;
	ForEachInCircle(Middle, Radius + FMath::Sqrt(LengthSquared) * 0.5f, [&](int32 Index)
	{
		float& Guard = Effects[Index].TrailGuard;
		if (Guard > 0.f) { return; }
		const FVector2f Offset = Positions[Index] - Start;
		const float Time = LengthSquared > UE_SMALL_NUMBER ? FMath::Clamp((Offset.X * Along.X + Offset.Y * Along.Y) / LengthSquared, 0.f, 1.f) : 0.f;
		const float Reach = Radius + Radii[Index];
		if (FVector2f::DistSquared(Positions[Index], Start + Along * Time) > Reach * Reach) { return; }
		Guard += Interval;
		++Hits;
		Hurt(Index, FVector2f(0.f, 0.f), Damage, 0.f, Effect, Source);
	});
	return Hits;
}

int32 FHordeSim::HitBurst(const FVector2f& Center, float Radius, float Damage, float Bonus, float Knockback, EHordeEffect Effect, EHordeDamage Source)
{
	int32 Hits = 0;
	ForEachInCircle(Center, Radius, [&](int32 Index)
	{
		FVector2f Direction;
		SimSplitLength(Positions[Index] - Center, States[Index].Facing * -1.f, Direction);
		++Hits;
		Hurt(Index, Direction, Damage + (HasEffect(Index, Effect) ? Bonus : 0.f), Knockback, Effect, Source);
	});
	return Hits;
}

int32 FHordeSim::Trample(const FVector2f& Center, float Radius, float Damage, float Knockback, int32 IgnoreSlot)
{
	const int32 Before = KillCount;
	ForEachInCircle(Center, Radius, [&](int32 Index)
	{
		// En boss tramper ikke ned den andre.
		if (States[Index].Slot == IgnoreSlot || (IgnoreSlot != INDEX_NONE && EnemyKinds::IsBoss(States[Index].Kind))) { return; }
		FVector2f Direction;
		SimSplitLength(Positions[Index] - Center, States[Index].Facing * -1.f, Direction);
		Hurt(Index, Direction, Damage, Knockback, EHordeEffect::None, EHordeDamage::Other);
	});
	return KillCount - Before;
}

void FHordeSim::ApplyEffect(int32 Index, EHordeEffect Effect)
{
	using namespace ElementEffects;
	if (!IsAlive(Index)) { return; }
	FHordeEffects& On = Effects[Index];
	switch (Effect)
	{
	case EHordeEffect::None: break;
	case EHordeEffect::Burning: On.Burn = BurnTime; break;
	case EHordeEffect::Resonance:
		On.ChargeLeft = ChargeTime;
		if (++On.Charges < GetMaxCharges()) { break; }
		PendingWaves.Add({ Positions[Index], 1.f });
		On.Charges = 0;
		// Den har nettopp tatt treffet som loeste ut boelgen.
		On.WaveGuard = WaveGuard;
		break;
	case EHordeEffect::Rooted:
		if (On.Root <= 0.f && On.RootGuard <= 0.f) 
		{
			On.Root = RootTime * EffectStrength * EnemyKinds::Get(States[Index].Kind).RootScale;
			On.RootAge = 0.f;
		}
		break;
	case EHordeEffect::Soaked: On.Soak = SoakedRules::Time; break;
	case EHordeEffect::Echo:
		if (On.Echo <= 0.f)
		{
			On.Echo = EchoRules::Delay;
			On.EchoDamage = 0.f;
		}
		break;
	case EHordeEffect::Crushed: On.Crush = CrushedRules::Time; break;
	case EHordeEffect::Magnetized: On.Magnet = MagnetRules::Time; break;
	case EHordeEffect::Inked:
		// Skaden som alt ligger i summen, er fra foer den ble merket. Den regnes som dens egen, saa den ikke faar noe av den.
		if (On.Ink <= 0.f) { On.InkGiven = InkPool; }
		On.Ink = InkedRules::Time;
		break;
	}
	if (Effect != EHordeEffect::None && On.ReactGuard <= 0.f) { React(Index); }
}

void FHordeSim::Stop(int32 Index, float Seconds)
{
	FHordeEnemyState& State = States[Index];
	if (IsAlive(Index) && !EnemyKinds::IsLarge(State.Kind)) { State.Stun = FMath::Max(State.Stun, Seconds); }
}

void FHordeSim::React(int32 Index)
{
	for (const FReactionRow& Row : ReactionRules::GetTable())
	{
		if (!HasEffect(Index, Row.First) || !HasEffect(Index, Row.Second)) { continue; }
		Effects[Index].ReactGuard = ReactionRules::Guard;
		if (Reactions.Num() < MaxReactions) { Reactions.Add({ Row.Reaction, Positions[Index] }); }
	}
}

void FHordeSim::LoseHealth(FHordeEnemyState& State, float Damage, EHordeDamage Source)
{
	const float Lost = FMath::Clamp(Damage, 0.f, FMath::Max(0.f, State.Health));
	DamageDone[static_cast<int32>(Source)] += Lost;
	if (Lost > BiggestHit && Source != EHordeDamage::Other) { BiggestHit = Lost; }
	State.Health -= Damage;
}

bool FHordeSim::Hurt(int32 Index, const FVector2f& Direction, float Damage, float Knockback, EHordeEffect Effect, EHordeDamage Source)
{
	const float WetPush = SoakedRules::GetPushFactor(Effects[Index].Soak, EffectStrength);
	ApplyEffect(Index, Effect);
	// Bare angrepene til spilleren, ellers ville brannen i hagen holdt alle fast.
	const bool bAttack = Source == EHordeDamage::Basic || Source == EHordeDamage::Trail || Source == EHordeDamage::Burst;
	const EHordeEffect Also = bAttack && Effect != EHordeEffect::None && SecondEffect != Effect ? SecondEffect : EHordeEffect::None;
	ApplyEffect(Index, Also);
	auto Gives = [Effect, Also](EHordeEffect Wanted) { return Effect == Wanted || Also == Wanted; };
	FHordeEnemyState& State = States[Index];
	const FHordeEffects& On = Effects[Index];
	FVector2f& Push = Pushes[Index];
	// Roettene holder, uansett hvor hardt den treffes.
	Push = On.Root > 0.f ? FVector2f(0.f, 0.f) : Push + Direction * (Knockback * WetPush * EnemyKinds::Get(State.Kind).KnockScale);
	FVector2f ClampedDirection;
	const float PushLength = SimSplitLength(Push, FVector2f(0.f, 0.f), ClampedDirection);
	Push = ClampedDirection * FMath::Min(PushLength, SimMaxPush);

	const bool bBasic = Source == EHordeDamage::Basic;
	const float FirstHit = bBasic && !State.bHitBefore ? HitBonus.FirstHit : 1.f;
	State.bHitBefore |= bBasic;
	// Bosser som tramper, faar ikke hjelp av klyngen.
	const float Crowded = On.Crush > 0.f && Source != EHordeDamage::Other ? CrushedRules::GetDamageFactor(On.Crowd, EffectStrength) : 1.f;
	const float Held = bAttack && On.Root > 0.f ? RootedDamage : 1.f;
	const float Taken = Damage * State.HurtScale * FirstHit * Crowded * Held;
	if (bAttack && On.Ink > 0.f)
	{
		// Bare livet den hadde igjen, saa et overdrevent slag ikke deler mer enn det tok.
		const float Given = FMath::Clamp(Taken, 0.f, State.Health);
		Effects[Index].InkGiven += Given;
		InkPool += Given;
	}
	State.LastHit = Taken;
	LoseHealth(State, Taken, Source);
	AddMark(Index, Taken, Source, false);
	if (Gives(EHordeEffect::Echo)) { Effects[Index].EchoDamage += EchoRules::GetDamage(Taken, EffectStrength); }
	if (bBasic && State.Health > 0.f && State.Health < State.MaxHealth * HitBonus.ExecuteBelow && !EnemyKinds::IsBoss(State.Kind)) { LoseHealth(State, State.Health, Source); }
	State.Flash = 1.f;
	// Uten dytt heller ingen stans: sporet skal ikke bremse. Store fiender stopper ikke opp for hvert treff.
	if (Knockback > 0.f && !EnemyKinds::IsLarge(State.Kind)) { State.Stun = SimStunTime; }
	if (State.Health > 0.f) { return false; }

	// Drept foer full ladning: svakere boelge, saa et sterkere vaapen aldri fjerner den. Bare fra lydtreff, saa boelger ikke starter nye.
	if (Gives(EHordeEffect::Resonance) && On.Charges > 0)
	{
		PendingWaves.Add({ Positions[Index], static_cast<float>(On.Charges) / static_cast<float>(GetMaxCharges()) });
	}
	Die(Index, Gives(EHordeEffect::Rooted) || On.Root > 0.f);
	return true;
}

void FHordeSim::AddMark(int32 Index, float Amount, EHordeDamage Source, bool bBurn)
{
	// Other er bosser som tramper, ikke spilleren.
	if (!bMarking || Amount <= 0.f || Source == EHordeDamage::Other || Marks.Num() >= MaxMarks) { return; }
	Marks.Add({ Positions[Index], Radii[Index], Amount, Source, bBurn });
}

void FHordeSim::Die(int32 Index, bool bFlower)
{
	FHordeEnemyState& State = States[Index];
	State.Health = 0.f;
	--AliveCount;
	--AliveByKind[static_cast<int32>(State.Kind)];
	++KillCount;
	if (Awakening.bKindredFlame && Effects[Index].Burn > 0.f && PendingFlames.Num() < AwakeningRules::MaxFlames) { PendingFlames.Add(Positions[Index]); }
	if (Awakening.bBurstBloom && Effects[Index].Root > 0.f) { PendingBursts.Add(Positions[Index]); }
	Deaths.Add({ Positions[Index], bFlower, State.Kind, Effects[Index].Magnet > 0.f, State.LastHit });
	if (Dying.Num() >= MaxDying)
	{
		ReleaseSlot(Dying[0].Slot, Dying[0].Kind);
		Dying.RemoveAtSwap(0, EAllowShrinking::No);
	}
	FHordeDying& Dead = Dying.AddDefaulted_GetRef();
	Dead.Position = Positions[Index];
	Dead.Velocity = Pushes[Index];
	Dead.Facing = State.Facing;
	Dead.Radius = Radii[Index];
	Dead.Phase = State.Phase;
	Dead.Slot = State.Slot;
	Dead.Kind = State.Kind;
	State.Slot = INDEX_NONE;
}

// --- Effekter ---

void FHordeSim::SetLure(const FVector2f& Position, float Radius, float Seconds)
{
	LurePosition = Position;
	LureRadius = FMath::Max(0.f, Radius);
	LureLeft = FMath::Max(0.f, Seconds);
}

void FHordeSim::ShareInk(float H, bool bDamage)
{
	// Klokken gaar bare naar noe venter, saa det foerste treffet alltid gir samme pause.
	if (InkPool <= 0.f) { return; }
	InkClock += H;
	if (bDamage && InkClock < InkedRules::Interval) { return; }
	const float Pool = InkPool;
	InkPool = 0.f;
	InkClock = 0.f;
	for (int32 Index = 0; Index < Effects.Num(); ++Index)
	{
		FHordeEffects& On = Effects[Index];
		const float Own = On.InkGiven;
		On.InkGiven = 0.f;
		if (!bDamage || On.Ink <= 0.f || !IsAlive(Index)) { continue; }
		const float Damage = InkedRules::GetDamage(Pool, Own, EffectStrength);
		if (Damage <= 0.f) { continue; }
		// Tar livet rett ut, ikke gjennom Hurt, saa delt skade aldri deles videre. Ingen skadetall: hele horden ville faatt et hver gang.
		On.InkFlash = InkedRules::FlashTime;
		LoseHealth(States[Index], Damage, EHordeDamage::Effect);
		if (States[Index].Health <= 0.f) { Die(Index, On.Root > 0.f); }
	}
}

void FHordeSim::StepAwakening(bool bDamage)
{
	// De som doer av dette, venter til neste steg. Da ser man kjeden gaa.
	const int32 NumBursts = bDamage ? PendingBursts.Num() : 0;
	for (int32 Number = 0; Number < NumBursts; ++Number)
	{
		const FVector2f Center = PendingBursts[Number];
		ForEachInCircle(Center, AwakeningRules::BurstRadius, [&](int32 Index)
		{
			FHordeEffects& On = Effects[Index];
			if (On.BurstGuard > 0.f) { return; }
			On.BurstGuard = AwakeningRules::BurstGuard;
			FVector2f Direction;
			SimSplitLength(Positions[Index] - Center, States[Index].Facing * -1.f, Direction);
			Hurt(Index, Direction, AwakeningRules::BurstDamage * EffectStrength, AwakeningRules::BurstKnockback, EHordeEffect::None, EHordeDamage::Effect);
		});
		if (StruckBursts.Num() < MaxAwakeningEvents) { StruckBursts.Add(Center); }
	}
	if (bDamage) { PendingBursts.RemoveAt(0, NumBursts, EAllowShrinking::No); }
	else { PendingBursts.Reset(); }

	for (const FVector2f& From : PendingFlames)
	{
		const int32 Next = bDamage ? FindNearest(From, AwakeningRules::FlameRange, EHordeEffect::None, EHordeEffect::Burning) : INDEX_NONE;
		if (Next == INDEX_NONE) { continue; }
		ApplyEffect(Next, EHordeEffect::Burning);
		if (Leaps.Num() < MaxAwakeningEvents) { Leaps.Add({ From, Positions[Next] }); }
	}
	PendingFlames.Reset();
}

void FHordeSim::StepEffects(float H, bool bDamage)
{
	using namespace ElementEffects;
	const int32 KillsBefore = KillCount;
	if (PendingWaves.Num() > 0 && bDamage)
	{
		// Den sterkeste foerst, for hver fiende tar bare skade fra en.
		PendingWaves.Sort([](const FHordeWave& A, const FHordeWave& B) { return A.Strength > B.Strength; });
		for (const FHordeWave& Wave : PendingWaves)
		{
			ForEachInCircle(Wave.Position, Wave.GetRadius(), [&](int32 Index)
			{
				FHordeEffects& On = Effects[Index];
				if (On.WaveGuard > 0.f) { return; }
				On.WaveGuard = WaveGuard;
				FVector2f Direction;
				SimSplitLength(Positions[Index] - Wave.Position, States[Index].Facing * -1.f, Direction);
				Hurt(Index, Direction, WaveDamage * EffectStrength * Wave.Strength, WaveKnockback * Wave.Strength, EHordeEffect::None, EHordeDamage::Effect);
			});
			StruckWaves.Add(Wave);
		}
	}
	PendingWaves.Reset();
	ShareInk(H, bDamage);
	StepAwakening(bDamage);

	for (int32 Index = 0; Index < Effects.Num(); ++Index)
	{
		if (!IsAlive(Index)) { continue; }
		FHordeEffects& On = Effects[Index];
		On.WaveGuard = FMath::Max(0.f, On.WaveGuard - H);
		On.RootGuard = FMath::Max(0.f, On.RootGuard - H);
		On.Soak = FMath::Max(0.f, On.Soak - H);
		On.Magnet = FMath::Max(0.f, On.Magnet - H);
		On.Ink = FMath::Max(0.f, On.Ink - H);
		On.InkFlash = FMath::Max(0.f, On.InkFlash - H);
		On.BurstGuard = FMath::Max(0.f, On.BurstGuard - H);
		On.ReactGuard = FMath::Max(0.f, On.ReactGuard - H);
		if (On.Crush > 0.f)
		{
			On.Crush = FMath::Max(0.f, On.Crush - H);
			if (On.Crush <= 0.f) { On.Crowd = 0; }
		}
		if (On.Root > 0.f)
		{
			On.Root = FMath::Max(0.f, On.Root - H);
			On.RootAge += H;
			if (On.Root <= 0.f) { On.RootGuard = RootGuard; }
		}
		if (On.Charges > 0)
		{
			On.ChargeLeft -= H;
			if (On.ChargeLeft <= 0.f) { On.Charges = 0; }
		}
		if (On.Echo > 0.f)
		{
			On.Echo = FMath::Max(0.f, On.Echo - H);
			if (On.Echo <= 0.f && bDamage)
			{
				// Tar livet rett ut, ikke gjennom Hurt, saa et ekko aldri starter et nytt.
				LoseHealth(States[Index], On.EchoDamage, EHordeDamage::Effect);
				AddMark(Index, On.EchoDamage, EHordeDamage::Effect, false);
				States[Index].Flash = 1.f;
				if (StruckEchoes.Num() < MaxEchoes) { StruckEchoes.Add({ Positions[Index], Radii[Index] }); }
				if (States[Index].Health <= 0.f)
				{
					Die(Index, On.Root > 0.f);
					continue;
				}
			}
		}
		if (On.Burn > 0.f)
		{
			// Bare tiden som er igjen, saa samlet skade er lik ved alle bildefrekvenser.
			const float Burned = FMath::Min(H, On.Burn);
			On.Burn -= Burned;
			if (!bDamage) { continue; }
			const float Hurts = BurnPerSecond * EffectStrength * Burned;
			LoseHealth(States[Index], Hurts, EHordeDamage::Effect);
			if (bMarking)
			{
				// Ett tall i sekundet, og resten naar brannen slukker.
				On.BurnDone += Hurts;
				if (On.Burn <= 0.f || On.BurnDone >= 0.999f * BurnPerSecond * EffectStrength)
				{
					AddMark(Index, On.BurnDone, EHordeDamage::Effect, true);
					On.BurnDone = 0.f;
				}
			}
			if (States[Index].Health <= 0.f)
			{
				// Den doede av brannen, ogsaa naar det siste av den nettopp brant ut.
				On.Burn = FMath::Max(On.Burn, UE_KINDA_SMALL_NUMBER);
				Die(Index, On.Root > 0.f);
			}
		}
	}
	// Resten av steget regner med at alle lever.
	if (KillCount != KillsBefore) { RemoveDead(); }
}

// --- Bevegelse ---

void FHordeSim::Step(float DeltaSeconds, const FVector2f& PlayerPosition, bool bChase)
{
	RemoveDead();
	// Fanger ogsaa NaN. Lange hakk gir litt sakte film i stedet for ustabilitet.
	if (!(DeltaSeconds > 0.f)) { return; }
	const float Frame = FMath::Min(DeltaSeconds, SimMaxFrameTime);
	const int32 Steps = FMath::Max(1, FMath::CeilToInt(Frame / SimMaxSubStep - 0.01f));
	const float H = Frame / static_cast<float>(Steps);
	// En gang per bilde, som treffene fra sporet. Bare en vakt som loep ut akkurat naa, har en rest. Den som ikke er brukt, staar paa null.
	for (FHordeEffects& On : Effects) { On.TrailGuard = On.TrailGuard > 0.f ? On.TrailGuard - Frame : 0.f; }
	for (int32 Index = 0; Index < Steps; ++Index) { SubStep(H, PlayerPosition, bChase); }

	for (int32 Index = Dying.Num() - 1; Index >= 0; --Index)
	{
		FHordeDying& Dead = Dying[Index];
		Dead.Age += Frame;
		Dead.Position += Dead.Velocity * Frame;
		Dead.Velocity *= FMath::Exp(-SimPushDecay * Frame);
		if (Dead.Age >= DeathDuration)
		{
			ReleaseSlot(Dead.Slot, Dead.Kind);
			Dying.RemoveAtSwap(Index, EAllowShrinking::No);
		}
	}
}

void FHordeSim::SubStep(float H, const FVector2f& PlayerPosition, bool bChase)
{
	Clock += H;
	LureLeft = bChase ? FMath::Max(0.f, LureLeft - H) : 0.f;
	StepEffects(H, bChase);
	EnsureGrid();
	OldPositions = Positions;
	bAnyCrushed = false;
	for (int32 Index = 0; Index < Positions.Num(); ++Index)
	{
		// Bosser og andre tunge er ikke med, ellers ble horden dratt etter dem.
		if (Effects[Index].Crush <= 0.f || EnemyKinds::IsLarge(States[Index].Kind)) { continue; }
		if (!bAnyCrushed) { Gravity.Reset(); }
		bAnyCrushed = true;
		Gravity.Add(Positions[Index]);
	}
	const float Steer = FMath::Min(1.f, SimSteerRate * H);
	const float Turn = FMath::Min(1.f, 10.f * H);
	const float PushKeep = FMath::Exp(-SimPushDecay * H);
	const float ReferenceSteps = H / SimMaxSubStep;
	const float SeparationShare = 1.f - FMath::Pow(1.f - SimSeparationStrength, ReferenceSteps);
	const float MaxSeparation = SimMaxSeparationStep * ReferenceSteps;

	for (int32 Index = 0; Index < Positions.Num(); ++Index)
	{
		FHordeEnemyState& State = States[Index];
		const FVector2f Position = OldPositions[Index];
		const float Radius = Radii[Index];
		const float KindSpeed = EnemyKinds::Get(State.Kind).Speed * (EnemyKinds::IsBoss(State.Kind) ? 1.f : Pace);

		const bool bDriven = bChase && State.bDriven;
		FVector2f DriveDirection;
		const float DriveSpeed = SimSplitLength(State.Drive, State.Facing, DriveDirection);
		FVector2f Direction;
		bool bAtLure = false;
		if (bDriven && DriveSpeed > 1.f)
		{
			Direction = DriveDirection;
		}
		else if (bChase)
		{
			const bool bLured = !EnemyKinds::IsLarge(State.Kind) && IsLured(Position);
			const float Distance = SimSplitLength((bLured ? LurePosition : PlayerPosition) - Position, State.Facing, Direction);
			// Stiller seg rundt lokkemaaten, som rundt spilleren.
			bAtLure = bLured && Distance < Hordespill::PlayerRadius + Radius;
		}
		else
		{
			Direction = SimAngleToVector(State.Variation * UE_TWO_PI + 2.f * FMath::Sin(Clock * 0.5f + State.Variation * 40.f));
		}

		// Naboer: skyv fra hverandre, og finn ut om noen staar i veien.
		FVector2f Separation(0.f, 0.f);
		float Blocked = 0.f;
		float BlockedSide = 0.f;
		const bool bCrushed = Effects[Index].Crush > 0.f;
		int32 Crowd = 0;
		const int32 X = CellCoord(Position.X);
		const int32 Y = CellCoord(Position.Y);
		const int32 MinX = FMath::Max(0, X - 1);
		const int32 MaxX = FMath::Min(GridWidth - 1, X + 1);
		for (int32 Row = FMath::Max(0, Y - 1); Row <= FMath::Min(GridWidth - 1, Y + 1); ++Row)
		{
			const int32 RowEnd = CellStart[Row * GridWidth + MaxX + 1];
			for (int32 Place = CellStart[Row * GridWidth + MinX]; Place < RowEnd; ++Place)
			{
				const int32 Other = CellItems[Place];
				if (Other == Index) { continue; }
				const FVector2f Offset = Position - CellPositions[Place];
				const float Contact = Radius + CellRadii[Place];
				const float Squared = Offset.SizeSquared();
				if (bCrushed && Squared < FMath::Square(Contact * CrushedRules::NeighbourReach) && Effects[Other].Crush > 0.f) { ++Crowd; }
				const float Near = Contact * 1.08f;
				if (Squared >= Near * Near) { continue; }

				// Samme punkt: en retning som er motsatt for de to.
				FVector2f Away;
				const float Distance = SimSplitLength(Offset, FVector2f(0.f, 0.f), Away);
				if (Distance <= 0.001f) { Away = SimAngleToVector(static_cast<float>(Index + Other) * 2.4f) * (Index < Other ? 1.f : -1.f); }
				if (Distance < Contact) { Separation += Away * ((Contact - Distance) * SeparationShare); }

				const float Ahead = -(Away.X * Direction.X + Away.Y * Direction.Y);
				if (Ahead > 0.5f)
				{
					Blocked = FMath::Max(Blocked, Ahead);
					BlockedSide += Direction.X * Away.Y - Direction.Y * Away.X;
				}
			}
		}
		if (bCrushed) { Effects[Index].Crowd = Crowd < CrushedRules::MaxNeighbours ? Crowd + CountCrushedBeyond(Index) : Crowd; }
		// De store viker bare for hverandre. Resten av horden maa flytte seg for dem.
		const bool bLarge = EnemyKinds::IsLarge(State.Kind);
		if (bLarge)
		{
			Separation = FVector2f(0.f, 0.f);
			Blocked = 0.f;
		}
		const int32 NumLarge = bLarge || CellNearLarge[Y * GridWidth + X] != 0 ? LargeItems.Num() : 0;
		for (int32 Place = 0; Place < NumLarge; ++Place)
		{
			const int32 Other = LargeItems[Place];
			if (Other == Index) { continue; }
			const FVector2f Offset = Position - OldPositions[Other];
			const float Contact = Radius + Radii[Other];
			if (Offset.SizeSquared() >= Contact * Contact) { continue; }
			FVector2f Away;
			const float Distance = SimSplitLength(Offset, SimAngleToVector(static_cast<float>(Index) * 2.4f), Away);
			Separation += Away * ((Contact - Distance) * SeparationShare);
		}

		FVector2f SeparationDirection;
		const float SeparationLength = SimSplitLength(Separation, FVector2f(0.f, 0.f), SeparationDirection);
		Separation = SeparationDirection * FMath::Min(SeparationLength, MaxSeparation);

		// I koe: brems og gli rundt den som staar foran. Uten dette presses horden sammen til en klump.
		// En fiende som stormer, holder farten, saa den gaar like langt som varselet viser.
		const float Soak = Effects[Index].Soak;
		const float WetSpeed = Soak > 0.f && !State.bThroughPlayer ? SoakedRules::GetSpeedFactor(Soak, EffectStrength, EnemyKinds::Get(State.Kind).RootScale) : 1.f;
		const float FullSpeed = WetSpeed * (bDriven ? DriveSpeed : KindSpeed * State.SpeedScale * (bChase ? 1.f : 0.3f));
		FVector2f Desired = bDriven ? State.Drive * WetSpeed : Direction * FullSpeed;
		if (Blocked > 0.f && !State.bThroughPlayer)
		{
			const float Side = FMath::Abs(BlockedSide) > 0.15f ? FMath::Sign(BlockedSide) : (State.Variation < 0.5f ? -1.f : 1.f);
			const FVector2f Around(-Direction.Y * Side, Direction.X * Side);
			Desired = (Direction * 0.3f + Around * 0.4f) * FullSpeed;
		}
		if (bAtLure) { Desired = FVector2f(0.f, 0.f); }
		if (State.Stun > 0.f) { Desired *= 0.1f; }

		FVector2f& Velocity = Velocities[Index];
		FVector2f& Push = Pushes[Index];
		const bool bRooted = Effects[Index].Root > 0.f;
		if (bRooted)
		{
			Desired = FVector2f(0.f, 0.f);
			Velocity = Desired;
			Push = Desired;
			Separation = Desired;
		}
		Velocity += (Desired - Velocity) * Steer;
		FVector2f PushMove = Push * H;
		if (bCrushed && bAnyCrushed && bChase && !bRooted && !bLarge && !State.bThroughPlayer) { PushMove += Gravity.GetPull(Position, PlayerPosition) * H; }
		Positions[Index] = Position + Velocity * H + PushMove + Separation;
		KeepOutOfPlayerAndInArena(Index, PlayerPosition, ReferenceSteps);

		// Farten er det fienden faktisk fikk til, saa press ikke bygger seg opp i en stillestaaende klynge.
		FVector2f ActualDirection;
		const float ActualSpeed = SimSplitLength((Positions[Index] - Position - PushMove) / H, FVector2f(0.f, 0.f), ActualDirection);
		Velocity = ActualDirection * FMath::Min(ActualSpeed, FullSpeed);
		Push *= PushKeep;

		// Hjernen velger blikket med Aim naar den staar stille, ellers ser den dit den gaar.
		if (bDriven && DriveSpeed <= 1.f && State.Aim.SizeSquared() > 0.f) { SimSplitLength(State.Aim, Direction, Direction); }
		SimSplitLength(State.Facing + (Direction - State.Facing) * Turn, Direction, State.Facing);
		State.Flash = FMath::Max(0.f, State.Flash - H / SimFlashTime);
		State.Stun = FMath::Max(0.f, State.Stun - H);
		State.Age += H;
		if (bRooted) { continue; }
		State.Phase = FMath::Frac(State.Phase + H * (0.9f + 1.7f * FMath::Min(ActualSpeed, FullSpeed) / KindSpeed));
	}
	bGridDirty = true;
}

void FHordeSim::KeepOutOfPlayerAndInArena(int32 Index, const FVector2f& PlayerPosition, float StepScale)
{
	FVector2f& Position = Positions[Index];
	const float Limit = Hordespill::ArenaHalfSize - Radii[Index];
	const float Reach = Hordespill::PlayerRadius + Radii[Index];

	FVector2f Away;
	if (EnemyKinds::IsLarge(States[Index].Kind) || States[Index].bThroughPlayer)
	{
		// Kan ha stormet inn i spilleren, og skal gli rolig ut igjen i stedet for aa hoppe.
		const float Gap = Reach - SimSplitLength(Position - PlayerPosition, States[Index].Facing * -1.f, Away);
		if (Gap > 0.f && !States[Index].bThroughPlayer) { Position += Away * FMath::Min(Gap, SimMaxLargeStep * StepScale); }
		Position.X = FMath::Clamp(Position.X, -Limit, Limit);
		Position.Y = FMath::Clamp(Position.Y, -Limit, Limit);
		return;
	}
	if (SimSplitLength(Position - PlayerPosition, SimAngleToVector(static_cast<float>(Index) * 2.4f), Away) < Reach)
	{
		Position = PlayerPosition + Away * Reach;
	}
	const FVector2f Free = Position;
	Position.X = FMath::Clamp(Position.X, -Limit, Limit);
	Position.Y = FMath::Clamp(Position.Y, -Limit, Limit);
	if (Position == Free) { return; }

	// Klemt mellom spiller og vegg: gli langs veggen til det er plass.
	const FVector2f Offset = Position - PlayerPosition;
	if (Offset.SizeSquared() >= Reach * Reach) { return; }
	if (Position.X != Free.X)
	{
		const float Slide = FMath::Sqrt(FMath::Max(0.f, Reach * Reach - Offset.X * Offset.X));
		const float Side = Offset.Y >= 0.f ? 1.f : -1.f;
		const float Wanted = PlayerPosition.Y + Side * Slide;
		Position.Y = FMath::Abs(Wanted) <= Limit ? Wanted : PlayerPosition.Y - Side * Slide;
	}
	else
	{
		const float Slide = FMath::Sqrt(FMath::Max(0.f, Reach * Reach - Offset.Y * Offset.Y));
		const float Side = Offset.X >= 0.f ? 1.f : -1.f;
		const float Wanted = PlayerPosition.X + Side * Slide;
		Position.X = FMath::Abs(Wanted) <= Limit ? Wanted : PlayerPosition.X - Side * Slide;
	}
}
