#include "MeadowSim.h"

FMeadowSim::FMeadowSim(int32 Seed)
	: Random(Seed)
{
	Cells.SetNum(Meadow::GridSize * Meadow::GridSize);
	Active.Reserve(Cells.Num());
}

void FMeadowSim::SetGrass(TFunctionRef<bool(const FVector2f& Position)> HasGrass)
{
	using namespace Meadow;
	Active.Reset();
	BurningCount = 0;
	for (int32 Cell = 0; Cell < Cells.Num(); ++Cell)
	{
		const int32 X = Cell % GridSize;
		const int32 Y = Cell / GridSize;
		const bool bEdge = X == 0 || Y == 0 || X == GridSize - 1 || Y == GridSize - 1;
		Cells[Cell] = FCell();
		Cells[Cell].Stage = !bEdge && HasGrass(CellCenter(Cell)) ? EStage::Grass : EStage::Bare;
	}
}

void FMeadowSim::Reset(int32 Seed)
{
	Random.Initialize(Seed);
	for (const int32 Cell : Active)
	{
		Cells[Cell] = FCell();
		Cells[Cell].Stage = EStage::Grass;
	}
	Active.Reset();
	BurningCount = 0;
}

int32 FMeadowSim::CellAt(const FVector2f& Position)
{
	using namespace Meadow;
	const int32 X = FMath::FloorToInt32((Position.X + HalfSize) / CellSize);
	const int32 Y = FMath::FloorToInt32((Position.Y + HalfSize) / CellSize);
	return X >= 0 && Y >= 0 && X < GridSize && Y < GridSize ? Y * GridSize + X : INDEX_NONE;
}

FVector2f FMeadowSim::CellCenter(int32 Cell)
{
	using namespace Meadow;
	return FVector2f((Cell % GridSize + 0.5f) * CellSize - HalfSize, (Cell / GridSize + 0.5f) * CellSize - HalfSize);
}

float FMeadowSim::DistanceToLane(const FVector2f& Position, const FVector2f& Start, const FVector2f& Way)
{
	const FVector2f Offset = Position - Start;
	const float LengthSquared = FMath::Max(Way.X * Way.X + Way.Y * Way.Y, 1.f);
	const float Along = FMath::Clamp((Offset.X * Way.X + Offset.Y * Way.Y) / LengthSquared, 0.f, 1.f);
	return FMath::Sqrt(FVector2f::DistSquared(Offset, FVector2f(Way.X * Along, Way.Y * Along)));
}

bool FMeadowSim::IsBurning(const FVector2f& Position) const
{
	const int32 Cell = CellAt(Position);
	return Cell != INDEX_NONE && Cells[Cell].Stage == EStage::Burning;
}

float FMeadowSim::GetBurnt(int32 Cell) const
{
	const FCell& At = Cells[Cell];
	switch (At.Stage)
	{
	case EStage::Burning: return FMath::Clamp(At.Time / Meadow::CharTime, 0.f, 1.f);
	case EStage::Ash: return 1.f;
	case EStage::Growing: return 1.f - FMath::Clamp(At.Time / Meadow::GrowTime, 0.f, 1.f);
	default: return 0.f;
	}
}

float FMeadowSim::GetFlame(int32 Cell) const
{
	const FCell& At = Cells[Cell];
	if (At.Stage != EStage::Burning) { return 0.f; }
	return FMath::Clamp(FMath::Min(At.Time / 0.25f, (Meadow::BurnTime - At.Time) / 0.45f), 0.f, 1.f);
}

float FMeadowSim::GetAge(int32 Cell) const
{
	const FCell& At = Cells[Cell];
	return At.Stage == EStage::Growing ? 1.f : At.Stage == EStage::Ash ? FMath::Clamp(At.Time / Meadow::AshTime, 0.f, 1.f) : 0.f;
}

void FMeadowSim::GetFlames(const FVector2f& Near, float Reach, int32 Most, TArray<FMeadowFlame>& Out) const
{
	using namespace Meadow;
	Out.Reset();
	// Rundt ruten, saa naboene i listen er naboer i rutenettet.
	const struct { int32 Offset; FVector2f Way; } Sides[] = { { 1, FVector2f(1.f, 0.f) }, { GridSize, FVector2f(0.f, 1.f) }, { -1, FVector2f(-1.f, 0.f) }, { -GridSize, FVector2f(0.f, -1.f) } };
	for (int32 Index = Active.Num() - 1; Index >= 0; --Index)
	{
		const int32 Cell = Active[Index];
		const float Strength = GetFlame(Cell);
		const FVector2f Center = CellCenter(Cell);
		if (Strength <= 0.f || FVector2f::DistSquared(Center, Near) > Reach * Reach) { continue; }
		// Fast tilfeldighet per rute, saa ingenting hopper.
		FRandomStream Fixed(Cell * 7919 + 13);
		bool bFront = false;
		for (int32 Side = 0; Side < 4; ++Side)
		{
			// Ruten brenner, og da er den aldri i ytterste rad.
			if (!IsFresh(Cell + Sides[Side].Offset)) { continue; }
			bFront = true;
			const FVector2f Way = Sides[Side].Way;
			const FVector2f Along(-Way.Y, Way.X);
			for (int32 Spot = -1; Spot <= 1; ++Spot)
			{
				if (Out.Num() >= Most) { return; }
				// Hjoernene trekkes inn, ellers synes rutene.
				const bool bCorner = Spot != 0 && IsFresh(Cell + Sides[(Side + (Spot > 0 ? 1 : 3)) % 4].Offset);
				const float Push = 0.44f * CellSize - (bCorner ? 0.2f * CellSize : 0.f) + Fixed.FRandRange(-12.f, 12.f);
				FMeadowFlame& Flame = Out.AddDefaulted_GetRef();
				Flame.Place = Center + Way * Push + Along * (Spot * 0.32f * CellSize + Fixed.FRandRange(-10.f, 10.f));
				Flame.Out = Way;
				Flame.Strength = Strength;
				Flame.Seed = Cell * 13 + Side * 3 + Spot + 1;
				Flame.bSmall = Flame.Seed % 3 != 0;
			}
		}
		// Inne i ilden staar bare en og annen liten, saa man ser at det fortsatt er varmt der.
		if (bFront || Fixed.FRand() > 0.35f) { continue; }
		if (Out.Num() >= Most) { return; }
		FMeadowFlame& Flame = Out.AddDefaulted_GetRef();
		Flame.Place = Center + FVector2f(Fixed.FRandRange(-30.f, 30.f), Fixed.FRandRange(-30.f, 30.f));
		Flame.Strength = 0.6f * Strength;
		Flame.Seed = Cell * 13 + 12;
		Flame.bSmall = true;
	}
}

bool FMeadowSim::Light(int32 Cell, int32 Heat, int32 Limit, float Delay)
{
	FCell& At = Cells[Cell];
	if (At.Stage != EStage::Grass || BurningCount >= Limit) { return false; }
	At.Stage = EStage::Burning;
	// Litt ulik start, saa ruter som tennes sammen, ikke brenner i takt.
	At.Time = Random.FRandRange(0.f, 0.2f) - Delay;
	At.Heat = static_cast<uint8>(FMath::Clamp(Heat, 0, 255));
	At.bSpread = false;
	++BurningCount;
	Active.Add(Cell);
	return true;
}

int32 FMeadowSim::Ignite(const FVector2f& Center, float Radius, int32 Heat)
{
	using namespace Meadow;
	int32 Lit = 0;
	const int32 Middle = CellAt(Center);
	if (Middle != INDEX_NONE && Light(Middle, Heat, MaxBurning)) { ++Lit; }

	const int32 MinX = FMath::Max(0, FMath::FloorToInt32((Center.X - Radius + HalfSize) / CellSize));
	const int32 MaxX = FMath::Min(GridSize - 1, FMath::FloorToInt32((Center.X + Radius + HalfSize) / CellSize));
	const int32 MinY = FMath::Max(0, FMath::FloorToInt32((Center.Y - Radius + HalfSize) / CellSize));
	const int32 MaxY = FMath::Min(GridSize - 1, FMath::FloorToInt32((Center.Y + Radius + HalfSize) / CellSize));
	for (int32 Y = MinY; Y <= MaxY; ++Y)
	{
		for (int32 X = MinX; X <= MaxX; ++X)
		{
			const int32 Cell = Y * GridSize + X;
			const float Distance = FMath::Sqrt(FVector2f::DistSquared(CellCenter(Cell), Center));
			if (Distance > Radius || (Radius > WideRadius && Random.FRand() > WideShare)) { continue; }
			if (Light(Cell, Heat, MaxBurning, Distance / RollSpeed)) { ++Lit; }
		}
	}
	return Lit;
}

void FMeadowSim::Spread(int32 Cell)
{
	using namespace Meadow;
	FCell& From = Cells[Cell];
	From.bSpread = true;
	if (From.Heat == 0) { return; }
	const int32 Heat = From.Heat - 1;
	// Samme retning som vinden i gresset (M_Gress). En rute som brenner, er aldri i ytterste rad.
	const struct { int32 Offset; float WithWind; } Neighbors[] = { { 1, 0.8f }, { -1, -0.8f }, { GridSize, 0.6f }, { -GridSize, -0.6f } };
	for (const auto& Neighbor : Neighbors)
	{
		const float Chance = FMath::Lerp(SpreadAgainstWind, SpreadChance, 0.5f + 0.5f * Neighbor.WithWind);
		if (Random.FRand() < Chance) { Light(Cell + Neighbor.Offset, Heat, MaxSpreading); }
	}
}

void FMeadowSim::Step(float DeltaSeconds)
{
	using namespace Meadow;
	DeltaSeconds = FMath::Max(0.f, DeltaSeconds);
	// Baklengs, saa nye ruter bakerst venter til neste steg, og de ferdige kan byttes ut underveis.
	for (int32 Index = Active.Num() - 1; Index >= 0; --Index)
	{
		const int32 Cell = Active[Index];
		FCell& At = Cells[Cell];
		At.Time += DeltaSeconds;
		if (At.Stage == EStage::Burning)
		{
			if (!At.bSpread && At.Time >= SpreadDelay) { Spread(Cell); }
			if (At.Time < BurnTime) { continue; }
			At.Stage = EStage::Ash;
			At.Time -= BurnTime;
			--BurningCount;
		}
		if (At.Stage == EStage::Ash && At.Time >= AshTime)
		{
			At.Stage = EStage::Growing;
			At.Time -= AshTime;
		}
		if (At.Stage == EStage::Growing && At.Time >= GrowTime)
		{
			At = FCell();
			At.Stage = EStage::Grass;
			Active.RemoveAtSwap(Index, EAllowShrinking::No);
		}
	}
}
