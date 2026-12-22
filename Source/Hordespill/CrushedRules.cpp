#include "CrushedRules.h"

int32 FGravityField::Coord(float Value)
{
	return FMath::Clamp(FMath::FloorToInt((Value + Hordespill::ArenaHalfSize) / BlockSize), 0, Width - 1);
}

void FGravityField::Reset()
{
	for (FBlock& Block : Blocks) { Block = FBlock(); }
}

void FGravityField::Add(const FVector2f& Position)
{
	FBlock& Block = Blocks[Coord(Position.Y) * Width + Coord(Position.X)];
	Block.Sum += Position;
	++Block.Count;
}

FVector2f FGravityField::GetPull(const FVector2f& Position, const FVector2f& PlayerPosition) const
{
	const FVector2f None(0.f, 0.f);
	FVector2f Sum = None;
	int32 Count = 0;
	const int32 X = Coord(Position.X);
	const int32 Y = Coord(Position.Y);
	for (int32 Row = FMath::Max(0, Y - 1); Row <= FMath::Min(Width - 1, Y + 1); ++Row)
	{
		for (int32 Column = FMath::Max(0, X - 1); Column <= FMath::Min(Width - 1, X + 1); ++Column)
		{
			const FBlock& Block = Blocks[Row * Width + Column];
			Sum += Block.Sum;
			Count += Block.Count;
		}
	}
	// Den selv er med i summen.
	if (Count < 2) { return None; }
	const FVector2f ToCenter = Sum * (1.f / static_cast<float>(Count)) - Position;
	const float Distance = FMath::Sqrt(ToCenter.SizeSquared());
	// Saa stor plass tar klyngen. Innenfor er det ikke noe mer aa hente, og draget ville bare presset dem oppaa hverandre.
	const float Packed = Hordespill::EnemyRadius * FMath::Sqrt(static_cast<float>(Count));
	const float Speed = CrushedRules::PullSpeed * FMath::Clamp((Distance - Packed) / CrushedRules::PullFade, 0.f, 1.f);
	if (Speed <= 0.f) { return None; }
	FVector2f Pull = ToCenter * (Speed / Distance);

	const FVector2f ToPlayer = PlayerPosition - Position;
	const float PlayerSquared = ToPlayer.SizeSquared();
	if (PlayerSquared > UE_SMALL_NUMBER)
	{
		const float Toward = (Pull.X * ToPlayer.X + Pull.Y * ToPlayer.Y) / PlayerSquared;
		if (Toward > 0.f) { Pull = Pull - ToPlayer * Toward; }
	}
	return Pull;
}
